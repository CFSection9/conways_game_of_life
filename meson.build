project('conways_game_of_life', 'cpp',
  version: '1.0.0',
  default_options: ['cpp_std=c++23', 'warning_level=3', 'werror=true'])

add_project_arguments(
  '-Wpedantic',
  '-Wshadow',
  '-Wconversion',
  '-Wsign-conversion',
  language: 'cpp'
)

# Find raylib dependency
raylib_dep = dependency('raylib')

# Executable
executable('conways_game_of_life',
  'main.cpp',
  dependencies: [raylib_dep],
  install: true)
