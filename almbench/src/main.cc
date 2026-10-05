/*
 * Copyright (C) 2025-2026, Advanced Micro Devices. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without modification,
 * are permitted provided that the following conditions are met:
 * 1. Redistributions of source code must retain the above copyright notice,
 *    this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright notice,
 *    this list of conditions and the following disclaimer in the documentation
 *    and/or other materials provided with the distribution.
 * 3. Neither the name of the copyright holder nor the names of its contributors
 *    may be used to endorse or promote products derived from this software without
 *    specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND
 * ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
 * WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED.
 * IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT,
 * INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING,
 * BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA,
 * OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
 * WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 *
 */

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <iostream>
#include <cstring>
#include <map>
#include "dll_utils.h"
#include "alm_test.h"
#include "api_template.h"
#include "console_report.h"
#include "libm_yaml.h"
#include "generator.h"
#include <string>

// Helper to uppercase a string
static std::string to_upper(std::string s)
{
    std::transform(s.begin(), s.end(), s.begin(),
        [](unsigned char c) {
            return static_cast<char>(std::toupper(c));
        });
    return s;
}

static bool is_test_type(const std::string &s)
{
    return s == "CONF" || s == "ACCU" || s == "PERF";
}

static bool starts_with(const std::string &s, const std::string &prefix)
{
    return s.size() >= prefix.size() && s.compare(0, prefix.size(), prefix) == 0;
}

/*
 * print_usage:
 * Prints usage instructions for the program.
 */
void print_usage(const char *program_name)
{
    std::cerr << "Usage: " << program_name
              << " <shim_shared_library> <yaml_file>"
              << " [--api=<api>] [--type=<test_type>]"
              << " [--variant=<list>]"
              << " [--perf_mode=<mode>] [--seed=<uint>] [--verbose-mode]" << std::endl;
    std::cerr << "Description:\n"
              << "  This program loads shared libraries and "
              << "executes specified functions.\n"
              << "  Arguments:\n"
              << "    <shim_shared_library>    Path to the shim "
              << "shared library.\n"
              << "    <yaml_file>              Path to the YAML "
              << "configuration file.\n"
              << "    [--api=<api>]            Filter to one function "
              << "(e.g. --api=acos).\n"
              << "    [--type=<test_type>]     Filter: conf, accu, or "
              << "perf (case-insensitive).\n"
              << "    [--variant=<list>]       Run only these variants "
              << "(comma-separated, e.g. --variant=ss,vrs8).\n"
              << "    [--perf_mode=<mode>]     Performance measurement mode:\n"
              << "                             'throughput' (default),\n"
              << "                             'latency'.\n"
              << "    [--seed=<uint>]          Fixed RNG seed for reproducible\n"
              << "                             random inputs (decimal or 0x hex).\n"
              << "    [--verbose-mode]         Also write per-test YAML files to the\n"
              << "                             configured results directory.\n"
              << "  Options with values use --name=value form only.\n"
              << "  Output:\n"
              << "    Summary tables are printed to the console and written as HTML.\n"
              << "    The absolute HTML report path is printed at the end of the run.\n"
              << "    Reports are written under build/libm_testsuite_reports/\n"
              << "    (almbench_default_console.html, or almbench_verbose_mode.html\n"
              << "    with --verbose-mode).\n"
              << "  Note:\n"
              << "    The reference library is automatically loaded "
              << "at build time." << std::endl;
}

/*
 * apply_api / apply_type / apply_perf_mode:
 * Validate and store one --name=value option. process_libm() sets each test's
 * mode from the YAML test_type, so --type only filters the include list.
 */
static bool apply_api(const std::string &value, BenchArgs &)
{
    set_api_filter(value);
    return true;
}

static bool apply_type(const std::string &value, BenchArgs &)
{
    const std::string t = to_upper(value);
    if (!is_test_type(t)) {
        return false;
    }
    set_type_filter(t);
    return true;
}

static bool apply_variant(const std::string &value, BenchArgs &)
{
    set_variant_filter(value);
    return true;
}

static bool apply_perf_mode(const std::string &value, BenchArgs &bench_args)
{
    const std::string m = to_upper(value);
    if (m == "LATENCY") {
        bench_args.perf_mode = PerfMode::E_LATENCY;
        return true;
    }
    if (m == "THROUGHPUT") {
        bench_args.perf_mode = PerfMode::E_THROUGHPUT;
        return true;
    }
    return false;
}

static bool apply_seed(const std::string &value, BenchArgs &)
{
    try {
        size_t pos = 0;
        const unsigned long long seed = std::stoull(value, &pos, 0);
        if (pos != value.size()) {
            return false;
        }
        set_random_seed(static_cast<uint64_t>(seed));
        return true;
    } catch (...) {
        return false;
    }
}

struct ValueOption {
    const char *name;   /* --<name>=<value> */
    const char *alias;  /* legacy spelling, rejected with a hint */
    const char *values; /* shown in error messages */
    bool (*apply)(const std::string &, BenchArgs &);
};

static const ValueOption kValueOptions[] = {
    {"api",       nullptr,       "<api>",                apply_api},
    {"type",      "-t",          "<conf|accu|perf>",     apply_type},
    {"variant",   nullptr,       "<ss,vrs8,...>",        apply_variant},
    {"perf_mode", "--perf-mode", "<throughput|latency>", apply_perf_mode},
    {"seed",      nullptr,       "<uint>",               apply_seed},
};

/*
 * parse_cli_options:
 * Parses optional --name=value flags after the two required positional paths.
 */
static bool parse_cli_options(int argc, char *argv[], BenchArgs &bench_args)
{
    for (int i = 3; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--verbose-mode") {
            set_verbose_mode(true);
            continue;
        }

        const ValueOption *opt = nullptr;
        for (const auto &o : kValueOptions) {
            const std::string flag = std::string("--") + o.name;
            const bool legacy = arg == flag ||
                (o.alias && (arg == o.alias ||
                             starts_with(arg, std::string(o.alias) + "=")));
            if (legacy) {
                std::cerr << "Error: use " << flag << "=" << o.values << ".\n";
                return false;
            }
            if (starts_with(arg, flag + "=")) {
                opt = &o;
                break;
            }
        }

        if (opt) {
            const std::string value = arg.substr(std::strlen(opt->name) + 3);
            if (value.empty() || !opt->apply(value, bench_args)) {
                std::cerr << "Error: invalid --" << opt->name << "='" << value
                          << "'. Use --" << opt->name << "=" << opt->values
                          << ".\n";
                return false;
            }
            std::fprintf(stderr, "[%s] %s filter: %s\n", argv[0], opt->name,
                         value.c_str());
            continue;
        }

        if (!arg.empty() && arg[0] != '-') {
            std::cerr << "Error: positional arguments are not supported. Use --"
                      << (is_test_type(to_upper(arg)) ? "type" : "api") << "="
                      << arg << ".\n";
        } else {
            std::cerr << "Error: unknown option '" << arg << "'.\n";
        }
        return false;
    }
    return true;
}

/*
 * main:
 * Entry point for the test runner.
 */
int main(int argc, char *argv[])
{
    if (argc < 3) {
        print_usage(argv[0]);
        return 1;
    }

    std::vector<YamlInputs> params;
    std::string shimlib   = std::string(argv[1]);
    std::string yaml_file = std::string(argv[2]);

    // Force stderr to be unbuffered for immediate visibility
    setvbuf(stderr, nullptr, _IONBF, 0);
    std::fprintf(stderr, "[%s] starting. argc=%d\n", argv[0], argc);
    BenchArgs bench_args;

    if (!parse_cli_options(argc, argv, bench_args)) {
        print_usage(argv[0]);
        return 1;
    }

    std::string reflib    = REF_LIB;  // Use the hardcoded reference library
    struct AlmLibs almlibs = {};

    /* Load shim shared library */
    DL_HANDLE pshimobj = DL_LOAD(shimlib.c_str());
    if (!pshimobj) {
        std::cerr << "Error loading the shim library " << shimlib
                  << " - " << DL_ERROR() << std::endl;
        return -1;
    }
    DL_ERROR();

#ifdef _WIN32
    char dllPath[MAX_PATH];
    if (GetModuleFileNameA(pshimobj, dllPath, MAX_PATH)) {
        std::cout << "Shim DLL loaded from   : " << dllPath << std::endl;
    } else {
        std::cerr << "Failed to get shim DLL path. Error: " << GetLastError() << std::endl;
    }
#else
    std::cout << "Shim library loaded   : " << shimlib << std::endl;
#endif
    std::cout << "Mparith library: " << reflib.c_str() << std::endl;
    DL_HANDLE prefobj = DL_LOAD(reflib.c_str());
    if (!prefobj) {
        std::cerr << "Error loading the Mparith reference library - " << DL_ERROR() << std::endl;
        return -1;
    }
    DL_ERROR();

#ifdef _WIN32
    if (GetModuleFileNameA(prefobj, dllPath, MAX_PATH)) {
        std::cout << "Mparith DLL loaded from: " << dllPath << std::endl;
    } else {
        std::cerr << "Failed to get Mparith DLL path. Error: " << GetLastError() << std::endl;
    }
#else
    std::cout << "Mparith library loaded: " << reflib << std::endl;
#endif

    almlibs.pshimlib = pshimobj;
    almlibs.preflib  = prefobj;

    std::fprintf(stderr, "[%s] reading YAML: %s\n", argv[0], yaml_file.c_str());

    /* Read YAML file and populate test parameters */
    if (read_yaml_file(yaml_file, params) != 0) {
        std::cerr << "Error reading YAML file: " << yaml_file << std::endl;
        DL_CLOSE(pshimobj);
        DL_CLOSE(prefobj);
        return 1;
    }
    if (params.empty()) {
        std::cerr << "Error: no tests loaded from " << yaml_file << std::endl;
        DL_CLOSE(pshimobj);
        DL_CLOSE(prefobj);
        return 1;
    }

    /* Execute tests using loaded libraries */
    process_libm(&almlibs, params, bench_args);

    /* Clean up */
    DL_CLOSE(pshimobj);
    DL_CLOSE(prefobj);

    return 0;
}