project('twisty-cube','c',version:'1.0.0',license:'GPL-3.0-or-later',default_options:['c_std=c11','warning_level=3','optimization=2'])
glib=dependency('glib-2.0',include_type:'system')
engine=static_library('cube',['src/cube.c','src/i18n.c'],dependencies:glib)
core=declare_dependency(link_with:engine,dependencies:glib)
runner=executable('puzzle-runner','src/runner.c',dependencies:core)
test('game',executable('test-game','src/test.c',dependencies:core))
test('runner',runner,args:['--scramble','R U','--runs=2'],should_fail:false)
if get_option('app')
  deps=[core,dependency('gtk4',include_type:'system'),dependency('libadwaita-1',include_type:'system'),dependency('libsoup-3.0',include_type:'system'),dependency('json-glib-1.0',include_type:'system'),meson.get_compiler('c').find_library('m')]
  app=executable('twisty-cube',['src/main.c','src/view.c','src/ollama.c'],dependencies:deps,install:true)
  test('ollama',executable('test-ollama','src/ollama.c',c_args:['-DTEST'],dependencies:deps))
  test('view',executable('test-view',['src/test-view.c','src/view.c'],dependencies:deps))
  if get_option('ui_tests')
    test('ui',app,env:['CUBE_UI_TEST=1'])
  endif
  install_data('data/io.github.aigames.TwistyCube.desktop',install_dir:get_option('datadir')/'applications')
  install_data('data/io.github.aigames.TwistyCube.svg',install_dir:get_option('datadir')/'icons/hicolor/scalable/apps')
endif
