project('faad2', 'c', version : '2.11.4', default_options : ['warning_level=0'])

cc = meson.get_compiler('c')
m_dep = cc.find_library('m', required : false)

faad_args = [
  '-DHAVE_INTTYPES_H=1', '-DHAVE_MEMCPY=1', '-DHAVE_STRING_H=1',
  '-DHAVE_STRINGS_H=1', '-DHAVE_SYS_STAT_H=1', '-DHAVE_SYS_TYPES_H=1',
  '-DAPPLY_DRC', '-DPACKAGE_VERSION="2.11.4"',
]
if cc.has_function('lrintf', prefix : '#include <math.h>', dependencies : m_dep)
  faad_args += '-DHAVE_LRINTF=1'
endif
faad_args += cc.get_supported_arguments('-ffloat-store', '-ffunction-sections', '-fdata-sections')

faad_lib = static_library('faad',
  files(
    'libfaad/bits.c', 'libfaad/cfft.c', 'libfaad/common.c', 'libfaad/decoder.c',
    'libfaad/drc.c', 'libfaad/drm_dec.c', 'libfaad/error.c', 'libfaad/filtbank.c',
    'libfaad/hcr.c', 'libfaad/huffman.c', 'libfaad/ic_predict.c', 'libfaad/is.c',
    'libfaad/lt_predict.c', 'libfaad/mdct.c', 'libfaad/mp4.c', 'libfaad/ms.c',
    'libfaad/output.c', 'libfaad/pns.c', 'libfaad/ps_dec.c', 'libfaad/ps_syntax.c',
    'libfaad/pulse.c', 'libfaad/rvlc.c', 'libfaad/sbr_dct.c', 'libfaad/sbr_dec.c',
    'libfaad/sbr_e_nf.c', 'libfaad/sbr_fbt.c', 'libfaad/sbr_hfadj.c',
    'libfaad/sbr_hfgen.c', 'libfaad/sbr_huff.c', 'libfaad/sbr_qmf.c',
    'libfaad/sbr_syntax.c', 'libfaad/sbr_tf_grid.c', 'libfaad/specrec.c',
    'libfaad/ssr.c', 'libfaad/ssr_fb.c', 'libfaad/ssr_ipqf.c', 'libfaad/syntax.c',
    'libfaad/tns.c'),
  include_directories : include_directories('libfaad', 'include'),
  c_args : faad_args,
  dependencies : m_dep)

faad_dep = declare_dependency(
  link_with : faad_lib,
  include_directories : include_directories('include'))
