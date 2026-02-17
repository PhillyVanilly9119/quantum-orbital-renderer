# ⚛️ Quantum Orbital Renderer

An interactive, real-time OpenGL renderer that visualizes hydrogen atom electron orbitals by directly computing the solutions to the Schrödinger equation on the GPU.

![C++17](https://img.shields.io/badge/C%2B%2B-17-blue.svg)
![OpenGL](https://img.shields.io/badge/OpenGL-3.3-green.svg)
![License](https://img.shields.io/badge/License-MIT-yellow.svg)

## 🔬 What Is This?

This application renders the **probability density** |Ψ(r,θ,φ)|² of the hydrogen atom's electron in real-time using volumetric raymarching. The wave functions are computed directly in the fragment shader — no precomputed textures or lookup tables.

The physics is derived from the analytical solutions to the **time-independent Schrödinger equation** for the hydrogen atom:

```
Ψ_nlm(r, θ, φ) = R_nl(r) · Y_lm(θ, φ)
```

Where:
- **R_nl(r)** is the radial wave function using Generalized Laguerre Polynomials
- **Y_lm(θ, φ)** are Real Spherical Harmonics using Associated Legendre Polynomials

### Quantum Numbers

| Symbol | Name | Range | Controls |
|--------|------|-------|----------|
| **n** | Principal | 1, 2, 3, … | Energy level / shell |
| **l** | Azimuthal | 0 to n−1 | Orbital shape (s, p, d, f…) |
| **m** | Magnetic | −l to +l | Orbital orientation |

## 🎮 Controls

| Key | Action |
|-----|--------|
| `WASD` | Move camera |
| `Mouse` | Look around (FPS-style) |
| `↑` / `↓` | Increase / Decrease **n** (principal quantum number) |
| `→` / `←` | Increase / Decrease **l** (azimuthal quantum number) |
| `.` / `,` | Increase / Decrease **m** (magnetic quantum number) |
| `Scroll` | Zoom (adjust FOV) |
| `ESC` | Exit |

Quantum number constraints (n ≥ 1, 0 ≤ l < n, |m| ≤ l) are enforced automatically.

## 📦 Prerequisites

- **C++17** compiler (GCC, Clang, or MSVC)
- **CMake** ≥ 3.10
- **OpenGL** 3.3+
- **GLFW3** — windowing & input
- **GLEW** — OpenGL extension loader
- **GLM** — math library (header-only)

### Install on Ubuntu/Debian

```bash
sudo apt-get install cmake g++ libglfw3-dev libglew-dev libglm-dev
```

### Install on macOS (Homebrew)

```bash
brew install cmake glfw glew glm
```

### Install on Arch Linux

```bash
sudo pacman -S cmake glfw-x11 glew glm
```

## 🔨 Building

```bash
git clone https://github.com/YOUR_USERNAME/quantum-orbital-renderer.git
cd quantum-orbital-renderer
mkdir build && cd build
cmake ..
make -j$(nproc)
```

Or use the included build script:

```bash
chmod +x build_and_run.sh
./build_and_run.sh
```

## 🚀 Running

```bash
cd build
./quantum_renderer
```

The application starts showing the **1s orbital** (n=1, l=0, m=0) — a spherical electron cloud around the nucleus. Use the arrow keys to explore different orbitals!

### Example Orbitals

| Orbital | n | l | m | Shape |
|---------|---|---|---|-------|
| 1s | 1 | 0 | 0 | Sphere |
| 2s | 2 | 0 | 0 | Sphere with radial node |
| 2p | 2 | 1 | 0 | Dumbbell (along z) |
| 2p | 2 | 1 | ±1 | Dumbbell (along x/y) |
| 3d | 3 | 2 | 0 | Cloverleaf |

## 🏗️ Project Structure

```
quantum-orbital-renderer/
├── CMakeLists.txt           # Build configuration
├── LICENSE                  # MIT License
├── README.md                # This file
├── build_and_run.sh         # Convenience build+run script
├── install_deps.sh          # Dependency installer (Ubuntu/Debian)
├── shaders/
│   ├── orbital.vert         # Vertex shader (full-screen quad)
│   └── orbital.frag         # Fragment shader (physics + raymarching)
└── src/
    └── main.cpp             # Application core (OpenGL setup, camera, input)
```

## 🧮 Implementation Details

### GPU-Based Wave Function Computation

The entire wave function is computed per-pixel in the fragment shader:

1. **Ray Setup** — Cast a ray from the camera through each pixel
2. **Raymarching** — Step along the ray in fixed increments
3. **At each sample point:**
   - Convert Cartesian → Spherical coordinates (r, θ, φ)
   - Compute radial part R_nl(r) using Generalized Laguerre Polynomials
   - Compute angular part Y_lm(θ,φ) using Associated Legendre + trig functions
   - Square the result: density = |R · Y|²
4. **Volume compositing** — Front-to-back alpha blending with tone mapping

### Color Coding

- **Blue** — s orbitals (l=0)
- **Orange** — p orbitals (l=1)
- **Green** — d orbitals (l=2)

## 🗺️ Roadmap

- [ ] Multi-electron atoms (Hartree-Fock approximation)
- [ ] Molecular orbital visualization (LCAO)
- [ ] Orbital phase coloring (positive/negative lobes)
- [ ] Cross-section slicing planes
- [ ] ImGui overlay for quantum number selection
- [ ] Probability isosurface rendering
- [ ] Time-dependent Schrödinger equation animation

## 📄 License

This project is licensed under the MIT License — see the [LICENSE](LICENSE) file for details.

## 🤝 Contributing

Contributions are welcome! Feel free to open issues or submit pull requests.

1. Fork the repository
2. Create your feature branch (`git checkout -b feature/amazing-feature`)
3. Commit your changes (`git commit -m 'Add amazing feature'`)
4. Push to the branch (`git push origin feature/amazing-feature`)
5. Open a Pull Request
