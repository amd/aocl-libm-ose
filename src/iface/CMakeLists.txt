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
set(ALM_IFACE_FUNCS acos acosh add addi asin asinh atan atanh cdfnorm cdfnorminv ceil cexp clog copysign cos cosh cospi cpow div divi erf erfc erfcinv erfinv exp exp10 exp2 fabs finite floor fmax fmaxi fmin fmini fmod frexp hypot ilogb ldexp linearfrac llrint llround log log2 logb lrint lround modf mul muli nan nextafter nexttoward pow powx remainder remquo rint round scalbln scalbn sin sincos sinh sinpi sub subi tanh tanpi trunc)

function(alm_iface_setup tgt)
    target_include_directories(${tgt}
                               PUBLIC  ${${PROJECT_PREFIX}_COMMON_INCLUDES}
                                       ${${PROJECT_PREFIX}_SDK_INCLUDES}
                               PRIVATE ${${PROJECT_PREFIX}_PRIVATE_INCLUDES}
                                       ${INCLUDE_PATHS})
    target_compile_options(${tgt} PRIVATE ${LIBMCFLAGS})
endfunction()

foreach(fn IN LISTS ALM_IFACE_FUNCS)
    add_library(iface_${fn} OBJECT iface_template.c)
    target_compile_definitions(iface_${fn} PRIVATE ALM_FUNC=${fn})
    alm_iface_setup(iface_${fn})
    list(APPEND libmobj $<TARGET_OBJECTS:iface_${fn}>)
endforeach()

# Remove once all iface/*.c files are converted to templates.
file(GLOB IFACE_SRC RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} "*.c")
list(REMOVE_ITEM IFACE_SRC iface_template.c)

add_library(iface OBJECT ${IFACE_SRC})
alm_iface_setup(iface)
list(APPEND libmobj $<TARGET_OBJECTS:iface>)
set(libmobj ${libmobj} PARENT_SCOPE)
