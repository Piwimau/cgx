demos = {'basic': 'basic.cpp'}

cpp = meson.get_compiler('cpp')
deps = []

if cpp.get_id() == 'gcc'
    # Required for some new C++23 features like `std::println()`.
    deps += cpp.find_library('stdc++exp')
endif

deps += cpp.find_library('m', required: false)
deps += dependency('sdl3')
deps += dependency('cgx')

foreach name, src : demos
    executable(name, src, dependencies: deps)
endforeach
