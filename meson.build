project('vndsk', 'c',
  version : '0.1',
  default_options : ['c_std=gnu11', 'warning_level=2'])

if meson.is_cross_build()
  add_project_arguments('-DKINDLE_BUILD', language : 'c')
endif

gtk_dep = dependency('gtk+-2.0')

executable('vndsk',
  'bridge.c', 'executor.c', 'gtk_main.c', 'gtkfuncs.c', 'scrint.c', 'var.c',
  dependencies : gtk_dep)

configure_file(input : 'vnds.ui', output : 'vnds.ui', copy : true)
configure_file(input : 'VNDSk.sh', output : 'VNDSk.sh', copy : true)
