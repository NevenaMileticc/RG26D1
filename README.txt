RG26D1 - Svetlosne zagonetke (struktura projekta)

src/main.cpp      prozor, igracka petlja, unos (mis, Q/E/R), povezivanje modula
src/math2d.h      V2, Col, dot/cross/normalize, rastojanje tacke od duzi, rotacija
src/optics.*      ogledala, prizma, Snelov zakon, disperzija, pracenje zraka (traceRay)
src/levels.*      struktura nivoa i mete, 4 nivoa
src/generator.*  proceduralno generisanje resivih nivoa (posle nivoa 4), algoritam ide unazad
src/text.*        tekst nacrtan od duzi (mali vektorski font)
src/confetti.*    sistem cestica za konfete (simulacija na CPU)
src/gl_utils.*    ucitavanje i kompajliranje sejdera
shaders/basic.*   glavni sejder: zraci, prizma, ogledala, mete, talasi pobede, tekst i dugme
shaders/confetti.*  sejder za konfete (point sprites)
extern/glad/      GLAD (generisan lokalno, nije u ovom ZIP-u, vidi dole)

Build:
  1. GLAD: pip3 install --user glad==0.1.36
           python3 -m glad --api gl=3.3 --profile core --generator c --out-path extern/glad
  2. cmake -S . -B build && cmake --build build
  3. ./build/game   (pokrenuti iz foldera projekta, zbog putanje do shaders/)
