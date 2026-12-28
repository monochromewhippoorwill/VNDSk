project('vndsk', 'c',
  version : '0.3',
  default_options : ['c_std=gnu11', 'warning_level=2'])

if meson.is_cross_build()
  gst = get_option('gst')
  add_project_arguments('-DKINDLE_BUILD', language : 'c')
  sysroot = meson.get_external_property('sys_root', '')
  if sysroot == ''
    error('Cross file needs a sys_root property so the GStreamer headers can be found')
  endif
  gstream_dep = declare_dependency(
    include_directories : include_directories(
      sysroot / 'usr/include/gstreamer-' + gst,
      sysroot / 'usr/include/libxml2',
      is_system : true),
    link_args : ['-lgstreamer-' + gst, '-Wl,--allow-shlib-undefined'])
else
  gst = '1.0'
  gstream_dep = dependency('gstreamer-1.0')
endif

extra_inc = []
if gst == '1.0'
  add_project_arguments('-DGST10', language : 'c')
  if meson.is_cross_build()
    glib_new = meson.get_external_property('glib_new', '')
    if glib_new == ''
      error('Cross file needs a glib_new property for the GStreamer 1.0 build')
    endif
    extra_inc = include_directories(
      glib_new / 'usr/include/glib-2.0',
      glib_new / 'usr/lib/arm-linux-gnueabihf/glib-2.0/include')
  endif
endif

add_project_arguments('-ffunction-sections', '-fdata-sections', language : 'c')
add_project_link_arguments('-Wl,--gc-sections', language : 'c')

add_project_arguments(
  '-DMA_NO_ENGINE', '-DMA_NO_DEVICE_IO', '-DMA_NO_RESOURCE_MANAGER',
  '-DMA_NO_NODE_GRAPH', '-DMA_NO_GENERATION', '-DMA_NO_ENCODING',
  language : 'c')

cc = meson.get_compiler('c')

faad_dep = subproject('faad2').get_variable('faad_dep')

gtk_dep = dependency('gtk+-2.0')
m_dep = cc.find_library('m', required : true)
dl_dep = cc.find_library('dl', required : true)
thread_dep = dependency('threads')
font_dep = dependency('fontconfig')
pango_dep = dependency('pangoft2')

vndsk_exe = executable('vndsk-BIG_forDebugCanDelete',
  'bridge.c', 'executor.c', 'gtk_main.c', 'gtkfuncs.c', 'scrint.c', 'var.c', 'miniaudio.c', 'audio.c', 'config.c',
  include_directories : extra_inc,
  dependencies : [gtk_dep, m_dep, dl_dep, thread_dep, gstream_dep, faad_dep, font_dep, pango_dep])

strip_prog = find_program('strip')
custom_target('vndsk',
  input : vndsk_exe,
  output : 'vndsk',
  command : [strip_prog, '-o', '@OUTPUT@', '@INPUT@'],
  build_by_default : true)

configure_file(input : 'vnds.ui', output : 'vnds.ui', copy : true)
configure_file(input : 'VNDSk.sh', output : 'VNDSk.sh', copy : true)
