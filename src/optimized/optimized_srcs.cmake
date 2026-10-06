#
# Copyright (C) 2026, Advanced Micro Devices. All rights reserved.
#
# Redistribution and use in source and binary forms, with or without modification,
# are permitted provided that the following conditions are met:
# 1. Redistributions of source code must retain the above copyright notice,
#    this list of conditions and the following disclaimer.
# 2. Redistributions in binary form must reproduce the above copyright notice,
#    this list of conditions and the following disclaimer in the documentation
#    and/or other materials provided with the distribution.
# 3. Neither the name of the copyright holder nor the names of its contributors
#    may be used to endorse or promote products derived from this software without
#    specific prior written permission.
#
# THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND
# ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
# WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED.
# IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT,
# INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING,
# BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA,
# OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
# WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
# ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
# POSSIBILITY OF SUCH DAMAGE.

# Included from src/optimized/CMakeLists.txt; the lists and template paths are
# exported to src/ with PARENT_SCOPE so that src/isa and src/arch can use them.

# ---------------------------------------------------------------------------
# Template-based array wrapper generation (AVX2 and AVX-512)
#
# Instead of maintaining individual vrda_*.c / vrsa_*.c files for each math
# function, we use a single template file that is compiled multiple times
# with different -DALM_FUNC=<name> definitions. This approach:
#   - Reduces code duplication (one template instead of ~30 nearly-identical files)
#   - Makes maintenance easier (fix once, apply everywhere)
#   - Keeps behavior consistent across all array wrappers
#
# The template files use the PASTE macro to construct function names from
# ALM_FUNC at compile time.
#
# These variables are defined here so they are available to both
# src/optimized/ (for filtering) and src/isa/, src/arch/ (for compilation).
# ---------------------------------------------------------------------------

# ---------------------------------------------------------------------------
# AVX2 template lists
# ---------------------------------------------------------------------------

# List of unary double functions for vrda AVX2 template.
# Each function generates a vrda_<name> wrapper (e.g., vrda_sin, vrda_cos).
# The wrapper calls the corresponding vrd4_<name> 4-wide vector function.
# NOTE: Keep in sync with VRDA_UNARY_AVX2_FUNCS in optimized_srcs.py (SCons).
set(VRDA_UNARY_AVX2_FUNCS
    sin cos tan tanh exp exp2 exp10 log log2
    asin acos atan sqrt round cosh fabs
    erf erfc erfinv erfcinv
    cdfnorm cdfnorminv
)

# List of unary float functions for vrsa AVX2 template.
# Each function generates a vrsa_<name> wrapper (e.g., vrsa_sinf, vrsa_cosf).
# The wrapper calls the corresponding vrs8_<name> 8-wide vector function.
# NOTE: Keep in sync with VRSA_UNARY_AVX2_FUNCS in optimized_srcs.py (SCons).
# NOTE: cbrtf excluded - standalone (no AVX-512 vrs16_* kernel for unified template).
set(VRSA_UNARY_AVX2_FUNCS
    sinf cosf tanf expf exp2f exp10f logf log2f log10f
    asinf atanf acosf sqrtf roundf fabsf
    erff erfcf tanhf coshf
)

# Template file paths for AVX2 array wrappers
set(AVX2_VRDA_TEMPLATE "${CMAKE_CURRENT_LIST_DIR}/vec/avx2/vrda_unary_avx2.c")
set(AVX2_VRSA_TEMPLATE "${CMAKE_CURRENT_LIST_DIR}/vec/avx2/vrsa_unary_avx2.c")

# ---------------------------------------------------------------------------
# AVX-512 template lists
# ---------------------------------------------------------------------------

# List of unary double functions for vrda AVX-512 template.
# Each function generates a vrda_<name> wrapper (e.g., vrda_sin, vrda_cos).
# The wrapper calls the corresponding vrd8_<name> 8-wide vector function.
# NOTE: Keep in sync with VRDA_UNARY_AVX512_FUNCS in optimized_srcs.py (SCons).
set(VRDA_UNARY_AVX512_FUNCS
    sin cos tan tanh exp exp2 exp10 log log2
    asin acos atan sqrt round cosh fabs
    erf erfc erfinv erfcinv
    cdfnorm cdfnorminv
)

# List of unary float functions for vrsa AVX-512 template.
# Each function generates a vrsa_<name> wrapper (e.g., vrsa_sinf, vrsa_cosf).
# The wrapper calls the corresponding vrs16_<name> 16-wide vector function.
# NOTE: Keep in sync with VRSA_UNARY_AVX512_FUNCS in optimized_srcs.py (SCons).
set(VRSA_UNARY_AVX512_FUNCS
    sinf cosf tanf expf exp2f exp10f logf log2f log10f
    asinf atanf acosf sqrtf roundf fabsf
    erff erfcf tanhf coshf
)

# Template file paths for AVX-512 array wrappers
set(AVX512_VRDA_TEMPLATE "${CMAKE_CURRENT_LIST_DIR}/vec/avx512/vrda_unary_avx512.c")
set(AVX512_VRSA_TEMPLATE "${CMAKE_CURRENT_LIST_DIR}/vec/avx512/vrsa_unary_avx512.c")
