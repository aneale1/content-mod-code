project('auditor-benchmark', 'cpp', default_options: ['cpp_std=c++17'])

incdir = include_directories('src')
#TODO include NTL + gmp in a wrap directory
ntl = dependency('ntl', required : true)
gmp = dependency('gmp', required : true)

vss_include_dirs = include_directories(['./src/'])
executable('demo',
  'src/main.cpp',
  'src/pedvss.cpp',
  'src/sharingutils.cpp',
  include_directories:vss_include_dirs,
  dependencies : [ntl, gmp])

vss_sources = [
  'src/pedvss.cpp',
  'src/sharingutils.cpp',
]

vss_lib = static_library('vss',
  vss_sources,
  dependencies : [ntl, gmp],
)

vss_dep = declare_dependency(
  link_with : vss_lib,
  include_directories : vss_include_dirs,
  dependencies : [ntl, gmp],
)

subdir('test')

