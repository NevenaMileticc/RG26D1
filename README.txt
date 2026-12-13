RG26D1 - Svetlosne zagonetke

IGRA
  Laser je fiksiran. Prevlacenjem (levi klik + mis) pomeras ogledala i prizmu, a Q/E ih rotiras.
  Cilj: oba kruga (mete) moraju da zasvetle. Svaka meta se pali samo svetloscu svoje boje,
  pa prizma mora da razlozi belu svetlost u spektar. 4 nivoa. R = restart nivoa, ESC = izlaz.

POKRETANJE (Linux / macOS / Windows, potrebni su samo CMake i C++ kompajler)
  cmake -S . -B build
  cmake --build build
  ./build/game              (Windows/Visual Studio: build\Debug\game.exe)
  Igra moze da se pokrene iz bilo kog foldera (putanja do shaders/ je ugradjena pri build-u).
  Biblioteke (GLFW 3.4, GLAD za OpenGL 3.3 Core) su u folderu external/, internet nije potreban.

STRUKTURA
  src/main.cpp        prozor, igracka petlja, unos (mis, Q/E/R), povezivanje modula
  src/math2d.h        V2, Col, dot/cross/normalize, rastojanje tacke od duzi, rotacija
  src/optics.*        ogledala, prizma, Snelov zakon, disperzija, pracenje zraka (traceRay)
  src/levels.*        struktura nivoa i mete, 4 nivoa
  src/text.*          tekst nacrtan od duzi (mali vektorski font)
  src/confetti.*      sistem cestica za konfete (simulacija na CPU)
  src/gl_utils.*      ucitavanje i kompajliranje sejdera
  shaders/basic.*     glavni sejder: zraci, prizma, ogledala, mete, talasi pobede, tekst i dugme
  shaders/confetti.*  sejder za konfete (point sprites)
  external/glfw, external/glad   biblioteke (preuzete iz materijala sa vezbi)
