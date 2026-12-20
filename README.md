# CGX

A basic software pathtracer.

## Motivation

As part of my bachelor's degree, I took an introductory course on computer
graphics that focused heavily on the classic rasterization pipeline and OpenGL
for rendering. Although we implemented a basic raytracer in the final
assignment, I wanted to dive deeper into that topic and learn more about
concepts like materials, indirect lighting, as well as techniques for improving
the quality and performance of renderers. My primary goal was to build a
pathtracer from scratch (i.e., without relying on third-party libraries) to gain
a deeper understanding of what happens between a scene description and the final
pixels shown on a monitor.

## Requirements and Usage

The pathtracer is implemented as a standalone C++ library without any
dependencies (except for the standard library). To build the project, you need
to have a C++23-compliant compiler and [Meson](https://mesonbuild.com/)
installed on your system. If you meet these requirements, you can go ahead by
following these steps:

1. Clone the repository to a directory of your choice:

   ```sh
   git clone https://github.com/Piwimau/cgx ./cgx
   cd ./cgx
   ```

2. Configure the build process:

   ```sh
   meson setup build
   ```

   By default, this will configure the build process to build an unoptimized
   debug version of the library. If you want to build an optimized release
   version instead, pass the option `--buildtype=release`:

   ```sh
   meson setup build --buildtype=release
   ```

   > [!TIP]
   >
   > Optionally specify the option `-Dnative=true` to enable machine-specific
   > optimizations, which may improve performance.

   The project also comes with an interactive demo. This demo depends on
   [SDL3](https://www.libsdl.org/) for window and input handling. If you want to
   try it out, make sure SDL3 is installed on your system and pass the option
   `-Ddemos=true` when configuring the build process.

3. Compile the project:

   ```sh
   meson compile -C build
   ```

4. Optionally, install the library and its headers to your system:

   ```sh
   meson install -C build
   ```

   > [!TIP]
   >
   > Instead of installing the library system-wide, you can also include it as a
   > subproject in your own project. For more information, see the [official
   > documentation](https://mesonbuild.com/Subprojects.html).

5. To run the interactive demo (provided you have enabled it during the
   configuration step), use the following command:

   ```sh
   ./build/basic
   ```

## Acknowledgements

I was originally inspired to start this project by [Sebastian
Lague's](https://www.youtube.com/@SebastianLague) raytracing series. I can
highly recommend watching it (and other videos on his channel) if you are
interested in computer graphics and related topics. Another good resource is the
book [Computer Graphics From
Scratch](https://gabrielgambetta.com/computer-graphics-from-scratch/) written by
Gabriel Gambetta. I had lots of fun working through it, although I did not
implement everything shown or mentioned in the book, most notably some of the
more advanced extensions. And last but not least, I found the tutorials of
[Learn OpenGL](https://learnopengl.com/) by Joey de Vries helpful.

## License

CGX is licensed under the MIT License. See the [LICENSE](LICENSE) file for more
information.
