# RG26D1 — Svetlosne zagonetke

Interaktivna 2D logička igra zasnovana na simulaciji geometrijske optike (refleksija, Snelov zakon prelamanja, totalna unutrašnja refleksija i disperzija bele svetlosti kroz staklenu prizmu). Projekat je realizovan kao prvi domaći zadatak iz predmeta **Računarska grafika** na Računarskom fakultetu (RAF), školska 2026/27. godina.

## Tehnologije i zavisnosti

* **Jezik:** C++17
* **Grafički API:** OpenGL 3.3 Core Profile
* **Eksterne biblioteke:**
  * **GLFW 3.4** — kreiranje prozora, OpenGL konteksta i obrada unosa (preuzima se automatski putem CMake `FetchContent`)
  * **GLAD (OpenGL 3.3 Core)** — lokalno generisan učitavač OpenGL funkcija (`extern/glad`)
* **Sistem za prevođenje:** CMake (verzija 3.16 ili novija)
* **Grafički resursi:** Svi vizuelni elementi (zraci sa glow efektom, optički objekti, mete, vektorski font, UI dugmad i čestice) iscrtavaju se potpuno proceduralno u GLSL šejderima, bez korišćenja spoljnih tekstura, slika ili fontova.

## Struktura projekta

```text
RG26D1/
├── CMakeLists.txt                  # Konfiguracija prevođenja i kopiranja šejdera
├── extern/glad/
│   ├── include/glad/glad.h         # Deklaracije OpenGL 3.3 Core funkcija
│   ├── include/KHR/khrplatform.h   # Platformski tipovi podataka
│   └── src/glad.c                  # Implementacija GLAD učitavača
├── shaders/
│   ├── basic.vert                  # Vertex šejder za full-screen quad
│   ├── basic.frag                  # Fragment šejder (scena, optika, SDF UI i tekst)
│   ├── confetti.vert               # Vertex šejder za sistem čestica
│   └── confetti.frag               # Fragment šejder za rotirajuće konfete
└── src/
    └── main.cpp                    # Glavna logika igre, ray casting i OpenGL petlja
```

## Prevođenje i pokretanje

### Preduslovi

* Kompajler sa podrškom za C++17 (`g++`, `clang++` ili MSVC)
* `CMake` (>= 3.16)
* Internet konekcija pri prvom konfigurisanju (radi preuzimanja biblioteke GLFW 3.4)
* Razvojne biblioteke za OpenGL / X11 ili Wayland na Linux sistemima (npr. `libgl1-mesa-dev`, `libx11-dev`, `libxrandr-dev`, `libxinerama-dev`, `libxcursor-dev`, `libxi-dev`)

### Koraci za build (Linux / macOS / MinGW)

Iz korenskog direktorijuma projekta pokrenuti:

```bash
cmake -S . -B build
cmake --build build
```

### Pokretanje aplikacije

Aplikacija učitava GLSL datoteke preko relativnih putanja (`shaders/basic.vert`, `shaders/basic.frag`, itd.), pa je potrebno pokrenuti je iz direktorijuma u kojem se nalazi folder `shaders` (korenski folder projekta ili `build` direktorijum nakon `POST_BUILD` kopiranja):

```bash
./build/game
```

Na Windows operativnom sistemu (Visual Studio):

```powershell
cmake -S . -B build
cmake --build build --config Release
.\build\Release\game.exe
```

## Kontrole i pravila igre

Cilj svakog od četiri nivoa jeste da se pomeranjem i rotiranjem staklene prizme i ogledala beli laserski snop razloži na spektar boja i usmeri ka svim metama odgovarajućih talasnih dužina.

| Kontrola | Opis akcije |
| :--- | :--- |
| **Levi klik miša** | Selektovanje ogledala ili prizme (selektovani objekat svetli žuto) |
| **Prevlačenje mišem** | Pomeranje selektovanog objekta po sceni |
| **`Q` / `E`** | Rotacija selektovanog objekta suprotno / u smeru kazaljke na satu (`1.5 rad/s`) |
| **`R`** | Restart trenutnog nivoa na početni raspored |
| **Klik na `NIVO n`** | Prelazak na naredni nivo nakon uspešnog rešavanja trenutnog |
| **`ESC`** | Izlaz iz aplikacije |

## Pregled implementiranih tehnika

* **Optička simulacija na CPU-u (`traceRay`):** Analitički proračun preseka zraka i duži u 2D prostoru, vektorska refleksija, Snelov zakon prelamanja, totalna unutrašnja refleksija (TIR) i Koši-jeva disperzija za 8 uzoraka talasnih dužina (`400–700 nm`).
* **Proceduralni GLSL šejderi:** Full-screen quad renderovanje sa aditivnim HDR *glow* efektom zraka, eksponencijalnim *tone mapping*-om (`1 - exp(-col)`), antialiasing ivicama (`smoothstep`) i SDF (Signed Distance Function) interaktivnim dugmetom.
* **Proceduralni tekst i čestice:** Vektorski font konstruisan od segmenata duži bez spoljnih font-biblioteka i sistem čestica (konfete) realizovan tehnikom *point sprites* (`GL_POINTS`).