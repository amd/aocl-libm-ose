#
# Copyright (C) 2024-2026, Advanced Micro Devices. All rights reserved.
#
# Redistribution and use in source and binary forms, with or without
# modification, are permitted provided that the following conditions are met:
# 1. Redistributions of source code must retain the above copyright notice,
#    this list of conditions and the following disclaimer.
# 2. Redistributions in binary form must reproduce the above copyright notice,
#    this list of conditions and the following disclaimer in the documentation
#    and/or other materials provided with the distribution.
# 3. Neither the name of the copyright holder nor the names of its contributors
#    may be used to endorse or promote products derived from this software
# without specific prior written permission.
#
# THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
# AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
# IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
# ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE
# LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
# CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
# SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
# INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
# CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
# ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
# POSSIBILITY OF SUCH DAMAGE.
#

# iface_template.c is compiled once per function with -DALM_FUNC=<name>.
# Keep in sync with iface_manifest.h.

# iface functions to be compiled from the template.
set(ALM_IFACE_FUNCS acos acosh add addi asin asinh atan atanh cdfnorm cdfnorminv ceil cexp clog copysign cos cosh cospi cpow div divi erf erfc erfcinv erfinv exp exp10 exp2 fabs finite floor fmax fmaxi fmin fmini fmod frexp hypot ilogb ldexp linearfrac llrint llround log log2 logb lrint lround modf mul muli nan nextafter nexttoward pow powx remainder remquo rint round scalbln scalbn sin sincos sinh sinpi sub subi tanh tanpi trunc)

function(alm_iface_setup tgt)
    target_include_directories(${tgt}
                               PUBLIC  ${${PROJECT_PREFIX}_COMMON_INCLUDES}
                                       ${${PROJECT_PREFIX}_SDK_INCLUDES}
                               PRIVATE ${${PROJECT_PREFIX}_PRIVATE_INCLUDES}
                                       ${INCLUDE_PATHS})
    target_compile_options(${tgt} PRIVATE ${LIBMCFLAGS})
endfunction()

# Custom iface functions that don't fit the template.
file(GLOB ALM_IFACE_CUSTOM_SRC CONFIGURE_DEPENDS
     RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} "custom/*.c")
set(ALM_IFACE_CUSTOM "")
foreach(src IN LISTS ALM_IFACE_CUSTOM_SRC)
    cmake_path(GET src STEM fn)
    if(fn IN_LIST ALM_IFACE_FUNCS)
        message(FATAL_ERROR
                "iface function listed as both template and custom: ${fn}")
    endif()
    list(APPEND ALM_IFACE_CUSTOM ${fn})
endforeach()

set(ALM_IFACE_ALL ${ALM_IFACE_FUNCS} ${ALM_IFACE_CUSTOM})
list(SORT ALM_IFACE_ALL)

# Compile and link files from both in alphabetical order.
foreach(fn IN LISTS ALM_IFACE_ALL)
    if(fn IN_LIST ALM_IFACE_CUSTOM)
        add_library(iface_${fn} OBJECT custom/${fn}.c)
    else()
        add_library(iface_${fn} OBJECT iface_template.c)
        target_compile_definitions(iface_${fn} PRIVATE ALM_FUNC=${fn})
    endif()
    alm_iface_setup(iface_${fn})
    list(APPEND libmobj $<TARGET_OBJECTS:iface_${fn}>)
endforeach()
set(libmobj ${libmobj} PARENT_SCOPE)
