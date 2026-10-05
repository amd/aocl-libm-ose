/*
 * Copyright (C) 2025-2026 Advanced Micro Devices. All rights reserved.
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

#include <yaml-cpp/yaml.h>
#include <algorithm>
#include <filesystem>
#include <cctype>
#include <sstream>
#include "alm_test.h"
#include "libm_yaml.h"
#include <cstdio>
#include <functional>
#include <unordered_map>

// Global filters (empty = no filter)
static std::string g_api_filter;
static std::string g_type_filter; // "CONF", "ACCU", "PERF" or empty
static std::vector<std::string> g_variant_filter; // empty = all variants

/*
 * Keys that inherit Common → File → test_set → Test.
 * Test-level values replace whole keys (no list merge).
 * perf_mode is a CLI flag, not a YAML field.
 * uth is positional with variants: a test that sets variants and omits
 * uth drops an inherited uth and uses per-variant defaults.
 */
static const char *const kInheritableKeys[] = {
    "type", "steps", "steps_mr", "variants", "uth",
    "warmup", "batch_size", "derived"
};

static YAML::Node common_map_from(const YAML::Node &n)
{
    if (!n || !n.IsMap())
        return YAML::Node();
    if (n["common"] && n["common"].IsMap())
        return n["common"];
    if (n["defaults"] && n["defaults"].IsMap())
        return n["defaults"];
    return YAML::Node();
}

static bool map_has_key(const YAML::Node &n, const char *key)
{
    if (!n || !n.IsMap())
        return false;
    for (auto it = n.begin(); it != n.end(); ++it) {
        if (it->first.IsScalar() && it->first.as<std::string>() == key)
            return true;
    }
    return false;
}

static void overlay_inheritable(YAML::Node &dst, const YAML::Node &src)
{
    if (!src || !src.IsMap())
        return;
    for (const char *key : kInheritableKeys) {
        if (map_has_key(src, key))
            dst[key] = YAML::Clone(src[key]);
    }
}

/*
 * Build the effective test node. Most specific wins:
 * suite common, file common/defaults, file keys, test_set common/defaults,
 * test_set keys, then the test.
 */
static YAML::Node apply_hierarchy(const YAML::Node &test,
                                  const YAML::Node &test_set,
                                  const YAML::Node &file,
                                  const YAML::Node &file_common,
                                  const YAML::Node &suite_common)
{
    YAML::Node effective;
    overlay_inheritable(effective, suite_common);
    overlay_inheritable(effective, file_common);
    overlay_inheritable(effective, file);
    overlay_inheritable(effective, common_map_from(test_set));
    overlay_inheritable(effective, test_set);
    if (test && test.IsMap()) {
        /*
         * yaml-cpp matches Node keys by identity, so subscripting with the
         * iterator key appends a duplicate and the later string lookup still
         * sees the inherited value. Key by the scalar so the test value replaces.
         */
        for (auto it = test.begin(); it != test.end(); ++it) {
            if (!it->first.IsScalar())
                continue;
            effective[it->first.as<std::string>()] = YAML::Clone(it->second);
        }
        if (map_has_key(test, "variants") && !map_has_key(test, "uth"))
            effective.remove(std::string("uth"));
    }

    /*
     * File-level type/steps/derived must not land on multi_range tests.
     * read_test rejects those keys next to multi_range, even if inherited.
     */
    if (map_has_key(test, "multi_range")) {
        static const char *const skip[] = {"type", "steps", "derived", "input"};
        for (const char *key : skip) {
            if (!map_has_key(test, key))
                effective.remove(std::string(key));
        }
    }
    return effective;
}

// Setters used by main.cc
void set_api_filter(const std::string& api)
{
    g_api_filter = api;
}

void set_type_filter(const std::string& type)
{
    // Caller (main.cc apply_type) validates and upper-cases the value.
    g_type_filter = type;
}

void set_variant_filter(const std::string& variants)
{
    // Report datatype labels (as shown in the console) mapped to yaml tokens,
    // so users can pass either form (e.g. --variant=s1s or --variant=ss).
    static const std::unordered_map<std::string, std::string> kLabelToToken = {
        {"s1s", "ss"},   {"s1d", "sd"},
        {"v4s", "vrs4"}, {"v8s", "vrs8"}, {"v16s", "vrs16"},
        {"v2d", "vrd2"}, {"v4d", "vrd4"}, {"v8d", "vrd8"},
    };

    // Parse a comma-separated list (e.g. "ss,vrs8") into lowercase tokens.
    g_variant_filter.clear();
    std::stringstream ss(variants);
    std::string token;
    while (std::getline(ss, token, ',')) {
        token.erase(0, token.find_first_not_of(" \t"));
        token.erase(token.find_last_not_of(" \t") + 1);
        if (token.empty()) continue;
        std::transform(token.begin(), token.end(), token.begin(), ::tolower);
        auto it = kLabelToToken.find(token);
        g_variant_filter.push_back(it != kLabelToToken.end() ? it->second : token);
    }
}

bool variant_selected(const std::string& variant)
{
    if (g_variant_filter.empty()) return true;
    std::string v = variant;
    std::transform(v.begin(), v.end(), v.begin(), ::tolower);
    return std::find(g_variant_filter.begin(), g_variant_filter.end(), v)
           != g_variant_filter.end();
}

// Utility: first path segment equals API (acos/..., tanh/...)
static bool firstSegmentEquals(const std::string& rel, const std::string& api) {
    if (api.empty()) return true;
    if (rel.empty()) return false;
    std::string s = rel;
    for (char& c : s) if (c == '\\') c = '/';
    auto pos = s.find('/');
    std::string head = (pos == std::string::npos) ? s : s.substr(0, pos);
    return head == api;
}

/*
 * Cloned hierarchy nodes lose their source location. Prefer the original
 * test node, and the original child when that key was written on the test.
 */
static YAML::Mark source_mark(const YAML::Node &origin, const YAML::Node &parsed,
                              const char *key)
{
    if (origin && origin.IsMap()) {
        if (key != nullptr && map_has_key(origin, key))
            return origin[key].Mark();
        return origin.Mark();
    }
    if (key != nullptr && parsed && parsed.IsMap() && map_has_key(parsed, key))
        return parsed[key].Mark();
    return parsed.Mark();
}

/*
 * read_test:
 * Parse a single test case from a YAML node and populate the YamlInputs struct.
 * Handles both single-value inputs and input ranges. The `id_registry` is
 * per-test_set state used for `multi_range:` ref resolution (last-wins for
 * normal test ids within the same test_set).
 * `origin` is the test map as written in the file, used for error locations.
 */
static int read_test(const YAML::Node &test, struct YamlInputs &param,
                     std::unordered_map<std::string, std::vector<InputRange>> &id_registry,
                     const YAML::Node &origin)
{
    std::string test_id = test["id"].as<std::string>();
    const YAML::Node multi_range_node = test["multi_range"];

    /* Optional description field (not stored) */
    if (test["description"]) {
        std::string description = test["description"].as<std::string>();
    }

    const YAML::Node input = test["input"];
    const YAML::Node expect = test["expect"];
    const YAML::Node type = test["type"];
    const YAML::Node steps       = test["steps"];
    const YAML::Node steps_mr    = test["steps_mr"];
    const YAML::Node variants = test["variants"];
    const YAML::Node exp_excep = test["expect_exception"];
    const YAML::Node uth = test["uth"];
    const YAML::Node warmup = test["warmup"];
    const YAML::Node batch_size = test["batch_size"];
    const YAML::Node derived_node = test["derived"];

    uint32_t n = 0;
    param.test_id = test_id;

    /*
     * multi_range branch: this test draws values from previously-declared
     * test ids and mixes them across vector lanes. The block replaces the
     * normal input:/type:/derived: triple entirely.
     */
    if (multi_range_node) {
        if (input || type || derived_node || steps) {
            throw YAML::Exception(source_mark(origin, test, nullptr),
                "test '" + test_id +
                "': multi_range cannot coexist with input/type/derived/steps; "
                 "use steps_mr for multi_range tests");
        }
        const YAML::Node refs_node = multi_range_node["refs"];
        if (!refs_node || !refs_node.IsSequence() || refs_node.size() < 1) {
            throw YAML::Exception(source_mark(origin, test, "multi_range"),
                "test '" + test_id +
                "': multi_range.refs must be a non-empty sequence");
        }

        MultiRangeGenConfig mr;
        std::size_t expected_arity = 0;
        for (std::size_t i = 0; i < refs_node.size(); i++) {
            std::string ref_id = refs_node[i].as<std::string>();
            auto it = id_registry.find(ref_id);
            if (it == id_registry.end()) {
                throw YAML::Exception(source_mark(origin, test, "multi_range"),
                    "test '" + test_id + "': ref '" + ref_id +
                    "' not found earlier in this test_set");
            }
            if (it->second.empty()) {
                throw YAML::Exception(source_mark(origin, test, "multi_range"),
                    "test '" + test_id + "': ref '" + ref_id +
                    "' has no range[] (unit test refs not supported)");
            }
            if (i == 0) {
                expected_arity = it->second.size();
            } else if (it->second.size() != expected_arity) {
                throw YAML::Exception(source_mark(origin, test, "multi_range"),
                    "test '" + test_id + "': ref '" + ref_id +
                    "' arity mismatch (expected " +
                    std::to_string(expected_arity) + ", got " +
                    std::to_string(it->second.size()) + ")");
            }

            MultiRangeRef entry;
            entry.ref_id = ref_id;
            entry.ranges = it->second;
            mr.refs.push_back(std::move(entry));
        }
        param.multi_range = std::move(mr);

        /* variants, uth, warmup, batch_size, steps for multi_range tests filled below. */
    }

    /*
     * Process input values (no single range parsing for multi_range tests):
     * - If the input is a sequence, treat it as a range [start, stop]
     * - Otherwise, treat it as a single value
     */
    if (!multi_range_node) {
        for (std::size_t i = 0; i < input.size(); i++) {
            const YAML::Node inp = input[i];

            if (inp.IsSequence()) {
                struct InputRange range;

                range.srt = inp[0].as<std::string>();
                range.stp = inp[1].as<std::string>();

                if (n == 0) {
                    range.type = type ? type[0].as<std::string>()
                                    : "expstep";
                } else {
                    range.type = (type && type[n])
                        ? type[n].as<std::string>()
                        : type[n - 1].as<std::string>();
                }

                range.count = steps ? steps[n].as<std::string>() : "1000";

                /* If type is "derived", populate derived config from YAML */
                if (range.type == "derived" && derived_node) {
                    const YAML::Node d_range = derived_node["range"];
                    if (!d_range || !d_range.IsSequence() || d_range.size() < 2)
                        throw YAML::Exception(source_mark(origin, test, "derived"),
                            "derived: 'range' must be a sequence of [start, stop]");
                    if (!derived_node["func"])
                        throw YAML::Exception(source_mark(origin, test, "derived"),
                            "derived: 'func' is required");

                    range.derived.emplace();
                    range.derived->z_srt   = d_range[0].as<std::string>();
                    range.derived->z_stp   = d_range[1].as<std::string>();
                    range.derived->z_type  = derived_node["type"]
                        ? derived_node["type"].as<std::string>() : "expstep";
                    range.derived->z_count = derived_node["steps"]
                        ? derived_node["steps"].as<std::string>() : "1000";
                    range.derived->func    = derived_node["func"].as<std::string>();
                } else if (range.type == "derived") {
                    throw YAML::Exception(source_mark(origin, test, nullptr),
                        "test '" + test_id + "': input[" + std::to_string(n) +
                        "] has type 'derived' but no 'derived:' block found");
                }

                param.range.push_back(range);
                n++;
            } else {
                param.input.push_back(inp.as<std::string>());
            }
        }
    }

    /* Validate: at most one input range may have type 'derived' */
    {
        int derived_count = 0;
        for (const auto& r : param.range)
            if (r.type == "derived") derived_count++;
        if (derived_count > 1)
            throw YAML::Exception(source_mark(origin, test, nullptr),
                "test '" + test_id + "': at most one input may have type 'derived', " +
                std::to_string(derived_count) + " found");
    }

    /* Read expected output value if present */
    if (expect) {
        /*
         * Complex scalar APIs (clog, cexp, cpow): legacy YAML used
         *   expect: [re, im]   (hex or decimal components)
         * libm_process passes xv to str_to_complex(), which requires
         *   "re+ i im"
         * so merge two scalars when present.
         *
         * Use YAML::Node::Scalar() for each part so unquoted hex integers
         * keep lexical "0x..." form; as<std::string>() can normalize to
         * decimal and break str_to_float / the complex regex.
         */
        auto expect_scalar_lex = [](const YAML::Node &n) -> std::string {
            if (!n || !n.IsScalar()) {
                return {};
            }
            return n.Scalar();
        };
        if (expect.IsSequence()) {
            if (expect.size() >= 2 &&
                (param.api_name == "clog" || param.api_name == "cexp" ||
                 param.api_name == "cpow")) {
                param.xv = expect_scalar_lex(expect[0]) + "+ i " +
                           expect_scalar_lex(expect[1]);
            } else if (expect.size() >= 1) {
                param.xv = expect_scalar_lex(expect[0]);
            }
        } else if (expect.IsScalar()) {
            param.xv = expect.Scalar();
        }
    }

    /* Read variants and concatenate them with semicolons */
    if (variants) {
        std::string vrts, vr;

        for (std::size_t i = 0; i < variants.size(); i++) {
            vrts += variants[i].as<std::string>() + ";";
        }

        if (!vrts.empty()) {
            vrts.pop_back(); /* Remove trailing semicolon */
        }

        param.variants = vrts;
    }

    /* Read expected exception if present */
    if (exp_excep) {
         std::string str;
         for (std::size_t i = 0; i < exp_excep.size(); i++)
         {

            str += exp_excep[i].as<std::string>() + ";";
         }
        if (!str.empty())
        {
            str.pop_back(); /* Remove trailing semicolon */
        }
        param.xxv = str;
    }

    /* uth[i] pairs with variants[i]. A longer uth used to be a hard error. */
    if (uth && uth.IsSequence()) {
        const std::size_t nvar = (variants && variants.IsSequence()) ? variants.size() : 0;
        if (uth.size() > nvar) {
            throw YAML::Exception(source_mark(origin, test, "uth"),
                "test '" + test_id + "': uth has more entries (" +
                std::to_string(uth.size()) + ") than variants (" +
                std::to_string(nvar) + ")");
        }
    }

    /* Read ULP threshold if present */
    if (uth) {
        std::string thold, ut, vr;

        for (std::size_t i = 0; i < uth.size(); i++) {
            ut = uth[i].as<std::string>() ;
            vr = (variants && variants[i]) ? variants[i].as<std::string>() : "";
            if(vr == "ss" || vr == "sd") {
                if(ut.empty()) {
                    ut = "0.5";
                }
            } else {
                if(ut.empty()) {
                    ut = "4.0"; /* Default ULP threshold for other variants */
                }
            }
            thold = thold + ut +  ";" ;
        }

        if (!thold.empty()) {
            thold.pop_back(); /* Remove trailing semicolon */
        }

        param.ulp_threshold = thold;
    }
    else if (variants) {
        std::string thold, ut, vr;

        for (std::size_t i = 0; i < variants.size(); i++) {
            vr = variants[i].as<std::string>() ;
            if(vr == "ss" || vr == "sd") {
                ut = "0.5";
            } else {
                ut = "4.0"; /* Default ULP threshold for other variants */
            }
            thold = thold + ut +  ";" ;
        }

        if (!thold.empty()) {
            thold.pop_back(); /* Remove trailing semicolon */
        }

        param.ulp_threshold = thold;
    }

    /* Read optional perf config */
    param.warmup_count = warmup ? warmup.as<std::string>() : "0";
    param.batch_size   = batch_size ? batch_size.as<std::string>() : "1";

    /*
     * For multi_range tests, `steps_mr:` is a top-level scalar that controls
     * total outer iterations (distinct from the per-range `steps:` sequence
     * used by normal tests).
     */
    if (multi_range_node) {
        if (!steps_mr || !steps_mr.IsScalar()) {
            throw YAML::Exception(source_mark(origin, test, nullptr),
                "test '" + test_id +
                "': multi_range tests require a top-level scalar 'steps_mr:'");
        }
        param.steps_mr = steps_mr.Scalar();
    }

    /*
     * Register range tests in the per-test_set id registry so later
     * multi_range tests can resolve refs. Normal ids use last-wins.
     */
    if (!multi_range_node) {
        id_registry[test_id] = param.range;
    }

    return 0;
}

std::string extractApiName(const std::string& id) {
   std::vector<std::string> prefixes = {
        "accu_", "perf_", "conf_",
         "unittest_", "vt_", " "
   };

    // Check for known prefixes
    for (const auto& prefix : prefixes) {
        if (id.length() > prefix.length() &&
            id.substr(0, prefix.length()) == prefix) {

            std::string remaining = id.substr(prefix.length());

            // Find next underscore to separate API name from suffix
            size_t nextUnderscore = remaining.find('_');
            if (nextUnderscore != std::string::npos) {
                return remaining.substr(0, nextUnderscore);
            }
            return remaining;
        }
    }
    // If no prefix found, check if ID starts with function name followed by underscore and digit
    // This handles cases like "log2_1", "cos_2", etc.
    size_t firstUnderscore = id.find('_');
    if (firstUnderscore != std::string::npos && firstUnderscore > 0) {
        // Check if what follows the underscore is a digit (indicating a test number)
        if (firstUnderscore + 1 < id.length() && std::isdigit(id[firstUnderscore + 1])) {
            return id.substr(0, firstUnderscore);
        }
    }

     return id; // Return original if no prefix found
}

/*
 * parse_yaml_content:
 * Process the actual test content from a YAML node.
 */
static int parse_yaml_content(const YAML::Node &config,
                              std::vector<struct YamlInputs> &params,
                              const YAML::Node &suite_common_in)
{
    YAML::Node suite_common;
    overlay_inheritable(suite_common, suite_common_in);
    // Helper to process a single test_sequence-like map block
    auto process_block = [&](const YAML::Node& seq) -> int {
        if (!seq || !seq.IsMap()) return 0;

        // Require test_sets key; test_sequence/function are optional
        const YAML::Node test_sets = seq["test_sets"];
        if (!test_sets || !test_sets.IsSequence()) return 0;

        std::string test_type = seq["test_sequence"]
            ? seq["test_sequence"].as<std::string>() : "";
        std::string function = seq["function"]
            ? seq["function"].as<std::string>() : "";

        const YAML::Node file_common = common_map_from(seq);

        // Support generic.yml using “function: allApis” by inferring from each test’s id
        const bool inferApiFromId = (function == "allApis");

        for (std::size_t j = 0; j < test_sets.size(); j++) {
            const YAML::Node test_set = test_sets[j];
            if (!test_set || !test_set.IsMap()) continue;

            /* Per-test_set registry: refs resolve only among sibling tests. */
            std::unordered_map<std::string, std::vector<InputRange>> id_registry;

            // Prefer "tests" array; if missing, synthesize from inline maps having "id"
            YAML::Node tests = test_set["tests"];
            if (!tests || !tests.IsSequence()) {
                YAML::Node synthetic = YAML::Load("[]");
                for (auto it = test_set.begin(); it != test_set.end(); ++it) {
                    if (it->first.IsScalar()) {
                        std::string key = it->first.as<std::string>();
                        if (key == "id" || key == "description" || key == "tests") continue;
                    }
                    const YAML::Node candidate = it->second;
                    if (candidate && candidate.IsMap() && candidate["id"]) {
                        synthetic.push_back(candidate);
                    }
                }
                tests = synthetic;
            }

            for (std::size_t k = 0; k < tests.size(); k++) {
                const YAML::Node test = tests[k];
                if (!test || !test.IsMap() || !test["id"]) continue;

                YamlInputs param;
                std::string id = test["id"].as<std::string>();

                // Derive API name: honor “function” unless it is “allApis”
                std::string apiName = inferApiFromId ? extractApiName(id)
                                                     : (function.empty() ? extractApiName(id) : function);

                param.api_name  = apiName;
                param.test_type = test_type;

                YAML::Node effective = apply_hierarchy(
                    test, test_set, seq, file_common, suite_common);
                read_test(effective, param, id_registry, test);
                params.push_back(param);
            }
        }
        return 0;
    };

    // Recursive walk: process any map containing test_sets and traverse children
    std::function<int(const YAML::Node&)> walk = [&](const YAML::Node& node) -> int {
        if (!node) return 0;
        if (node.IsMap()) {
            /*
             * Common-only map in this file (no test_sets): record it for
             * blocks in this file. Do not write process-global state.
             * List-item common is applied to the whole list before this walk.
             */
            if (!map_has_key(node, "test_sets")) {
                YAML::Node cm = common_map_from(node);
                if (cm && cm.IsMap())
                    overlay_inheritable(suite_common, cm);
            }
            if (map_has_key(node, "test_sets")) {
                int rc = process_block(node);
                if (rc != 0) return rc;
            }
            for (auto it = node.begin(); it != node.end(); ++it) {
                /*
                 * test_set maps are handled in process_block. Walking them
                 * would publish a test_set `common:` onto later blocks.
                 */
                if (it->first.IsScalar() && it->first.as<std::string>() == "test_sets")
                    continue;
                int rc = walk(it->second);
                if (rc != 0) return rc;
            }
            return 0;
        }
        if (node.IsSequence()) {
            /*
             * A list-item `common:`/`defaults:` applies to every block in
             * this list, including blocks that appear before it.
             */
            for (std::size_t i = 0; i < node.size(); ++i) {
                const YAML::Node item = node[i];
                if (!item || !item.IsMap() || map_has_key(item, "test_sets"))
                    continue;
                YAML::Node cm = common_map_from(item);
                if (cm && cm.IsMap())
                    overlay_inheritable(suite_common, cm);
            }
            for (std::size_t i = 0; i < node.size(); ++i) {
                int rc = walk(node[i]);
                if (rc != 0) return rc;
            }
            return 0;
        }
        return 0;
    };

    return walk(config);
}


// Detect master API map: keys are API names; values are null or sequence of file strings
static bool is_master_meta_key(const std::string &k)
{
    return k == "common" || k == "defaults" || k == "include";
}

static bool is_api_map(const YAML::Node& n) {
    if (!n || !n.IsMap()) return false;
    if (n["test_sequence"] && n["function"] && n["test_sets"]) return false;
    bool saw_api = false;
    for (auto it = n.begin(); it != n.end(); ++it) {
        if (!it->first.IsScalar()) return false;
        const std::string key = it->first.as<std::string>();
        if (is_master_meta_key(key))
            continue;
        const YAML::Node v = it->second;
        if (v && !v.IsSequence() && !v.IsNull()) return false;
        if (v && v.IsSequence()) {
            for (const auto& e : v) {
                if (!e.IsScalar()) return false;
            }
        }
        saw_api = true;
    }
    return saw_api;
}

// Classify test file by name for debug prints (correct suffix lengths)
static const char* classify_test_file(const std::string& path) {
    if (path.size() >= 9 && path.rfind("_conf.yml")   == path.size() - 9) return "CONF";
    if (path.size() >= 9 && path.rfind("_accu.yml")   == path.size() - 9) return "ACCU";
    if (path.size() >= 9 && path.rfind("_perf.yml") == path.size() - 9) return "PERF";
    return "TEST";
}

// Type filter based on filename suffix
static bool typeMatches(const std::string& path) {
    if (g_type_filter.empty()) return true;
    const char* kind = classify_test_file(path);
    return g_type_filter == kind;
}

static int handle_includes(const std::string &filename, std::vector<struct YamlInputs> &params,
                           const YAML::Node &suite_common_in, bool top_level = false)
{
    try {
        std::fprintf(stderr, "[yaml_read] open: %s\n", filename.c_str());
        YAML::Node config = YAML::LoadFile(filename);
        std::fprintf(stderr, "[yaml_read] loaded: %s\n", filename.c_str());

        std::filesystem::path current_file(filename);
        std::string base_dir = current_file.parent_path().string();

        YAML::Node suite_common;
        overlay_inheritable(suite_common, suite_common_in);
        YAML::Node file_common = common_map_from(config);
        if (file_common && file_common.IsMap())
            overlay_inheritable(suite_common, file_common);

        /*
         * Non-const operator[] turns a sequence into a map. Test files are
         * sequences, so look the key up without inserting.
         */
        if (map_has_key(config, "include") && config["include"]) {
            std::fprintf(stderr, "[yaml_read] include-list master: %s\n", filename.c_str());
            for (const auto& include_entry : config["include"]) {
                const std::string include_file = include_entry.as<std::string>();

                // Apply API filter (first path segment must match)
                if (!firstSegmentEquals(include_file, g_api_filter)) {
                    std::fprintf(stderr, "  [yaml_read] skip by API filter=%s: %s\n",
                                 g_api_filter.c_str(), include_file.c_str());
                    continue;
                }

                std::filesystem::path full_include_path =
                    (!include_file.empty() && include_file[0] == '/')
                        ? std::filesystem::path(include_file)
                        : std::filesystem::path(base_dir) / include_file;

                const std::string full = full_include_path.string();

                // Apply type filter (CONF/ACCU/PERF by filename suffix)
                if (!typeMatches(full)) {
                    std::fprintf(stderr, "  [yaml_read] skip by TYPE filter=%s: %s\n",
                                 g_type_filter.c_str(), full.c_str());
                    continue;
                }

                const char* kind = classify_test_file(full);
                std::fprintf(stderr, "  [yaml_read] Loading (%s): %s\n", kind, full.c_str());

                if (!std::filesystem::exists(full_include_path)) {
                    std::fprintf(stderr, "  [yaml_read] Missing: %s\n", full.c_str());
                    return -1;
                }
                int result = handle_includes(full, params, suite_common);
                if (result != 0) {
                    std::fprintf(stderr, "  [yaml_read] Error processing included file: %s\n", full.c_str());
                    return result;
                }
            }
            return 0;
        }

        // Case 2: API map (keys are API names)
        if (is_api_map(config)) {
            std::fprintf(stderr, "[yaml_read] api-map master: %s\n", filename.c_str());
            for (auto it = config.begin(); it != config.end(); ++it) {
                const std::string api = it->first.as<std::string>();
                if (is_master_meta_key(api))
                    continue;
                const YAML::Node node = it->second;

                // Apply API filter
                if (!g_api_filter.empty() && api != g_api_filter) {
                    std::fprintf(stderr, "  [yaml_read] skip API=%s (filter=%s)\n",
                                 api.c_str(), g_api_filter.c_str());
                    continue;
                }

                std::vector<std::filesystem::path> filesToLoad;

                if (node && node.IsSequence()) {
                    // Explicit per-API list
                    for (const auto& entry : node) {
                        const std::string rel = entry.as<std::string>();
                        std::filesystem::path p =
                            (!rel.empty() && rel[0] == '/')
                                ? std::filesystem::path(rel)
                                : std::filesystem::path(base_dir) / rel;
                        filesToLoad.push_back(p);
                    }
                } else {
                    // Auto defaults
                    std::filesystem::path apiDir = std::filesystem::path(base_dir) / api;
                    for (const auto& name : { api + "_conf.yml", api + "_accu.yml", api + "_perf.yml" }) {
                        filesToLoad.push_back(apiDir / name);
                    }
                }

                int loadedCount = 0;
                for (const auto& p : filesToLoad) {
                    const std::string full = p.string();

                    // Apply type filter
                    if (!typeMatches(full)) {
                        std::fprintf(stderr, "  [yaml_read] skip by TYPE filter=%s: %s\n",
                                     g_type_filter.c_str(), full.c_str());
                        continue;
                    }

                    const char* kind = classify_test_file(full);
                    std::fprintf(stderr, "  [yaml_read] Loading (%s): %s\n", kind, full.c_str());

                    if (!std::filesystem::exists(p)) {
                        std::fprintf(stderr, "  [yaml_read] Missing: %s\n", full.c_str());
                        continue;
                    }
                    int result = handle_includes(full, params, suite_common);
                    if (result != 0) {
                        std::fprintf(stderr, "  [yaml_read] Error processing included file: %s\n", full.c_str());
                        return result;
                    }
                    loadedCount++;
                }

                if (loadedCount == 0) {
                    std::fprintf(stderr, "  [yaml_read] Error: No test files found for API: %s\n", api.c_str());
                    return -1;
                }
            }
            return 0;
        }

        // Case 3: test file
        if (top_level && (!g_api_filter.empty() || !g_type_filter.empty())) {
            std::fprintf(stderr,
                "[yaml_read] Warning: --api/--type apply to master/include "
                "YAMLs only; ignored for %s\n", filename.c_str());
        }
        const char* kind = classify_test_file(filename);
        std::fprintf(stderr, "[yaml_read] Processing test file (%s): %s\n", kind, filename.c_str());
        int rc = parse_yaml_content(config, params, suite_common);
        std::fprintf(stderr, "[yaml_read] Done test file (%s): %s rc=%d\n", kind, filename.c_str(), rc);
        return rc;

    } catch (const YAML::Exception& e) {
        std::fprintf(stderr, "[yaml_read] YAML error in %s: %s\n", filename.c_str(), e.what());
        return -1;
    } catch (const std::filesystem::filesystem_error& e) {
        std::fprintf(stderr, "[yaml_read] File system error: %s\n", e.what());
        return -1;
    }
}
/*
 * read_yaml_file:
 * Load a YAML file and populate a vector of YamlInputs with parsed test cases.
 */
int read_yaml_file(const std::string &filename, std::vector<struct YamlInputs> &params)
{
    return handle_includes(filename, params, YAML::Node(), true);
}