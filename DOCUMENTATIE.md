# Proiect PG — Curte expozițională (OpenGL)

## 1. Scopul proiectului

Realizarea unei scene 3D fotorealiste simple, ușor de explicat în 5–10 minute, folosind librăriile din laborator: **OpenGL, GLFW, GLM, GLEW**, plus încărcarea de modele `.obj` și texturi (ca în laboratoarele CGIS).

Tema: o **curte expozițională** cu ceainic texturat, casă (farmhouse), stall, nanosuit, backpack, rock, glob, ceață, umbre de la soare și trei tipuri de lumină.

---

## 2. Cum se compilează și rulează

```bat
cd project_pg
build.bat
build\OpenGL_Project_PG.exe
```

Cerințe: MSYS2/MinGW cu `glfw3`, `glew`, `glm` (aceeași configurație ca la laboratoare).

---

## 3. Controale

| Tastă / acțiune | Efect |
|-----------------|--------|
| **WASD** | Mișcare cameră |
| **Mouse** | Privire (unghiuri Euler yaw / pitch) |
| **Space / Ctrl** | Sus / jos |
| **Q / E** | Rotație ceainic |
| **R / F** | Scalare ceainic |
| **Săgeți** | Translație ceainic |
| **J / L** | Rotație soare (direcția umbrelor) |
| **1** | Solid + smooth |
| **2** | Wireframe |
| **3** | Poligonal (flat shading) |
| **4** | Smooth |
| **B** | Ceață on/off |
| **V** | Lanternă spot (flashlight) on/off |
| **C** | Coliziuni on/off |
| **M** | Vizualizare shadow map |
| **Esc** | Ieșire |

---

## 4. Mapare pe baremul de notare

### (2p) Vizualizarea scenei — scalare, translație, rotație, cameră

- **Tastatură:** WASD + Space/Ctrl pentru cameră; Q/E, R/F, săgeți pentru ceainic.
- **Maus:** actualizează `yaw` și `pitch`; camera aplică matricea Euler  
  \( R = R_y(\text{yaw}) \cdot R_x(\text{pitch}) \)  
  apoi orientează vectorul forward implicit \((0,0,-1)\). Matricea view este `lookAt`.

Fișiere: `Camera.cpp`, secțiunile **PROJECT CODE** din `main.cpp`.

### (1p) Surse de lumină (cel puțin două, tipuri diferite)

1. **Direcțională (soare)** — `lightDir`; rotește cu J/L.
2. **Punctiformă (lampa locală)** — atenuare \( 1/(K_c + K_l d + K_q d^2) \).
3. **Spot (flashlight)** — atașată de cameră.

Implementare: `shaders/basic.frag`.

### (0.5p) Moduri solid / wireframe / poligonal / smooth

- **Solid / smooth:** `GL_FILL` + normale interpolate.
- **Wireframe:** `GL_LINE`.
- **Poligonal:** `GL_FILL` + normale pe față din `dFdx` / `dFdy`.

### (1p) Texturi și materiale

- Ceainic: `bricks2.jpg` + `bricks2_spec.jpg`
- Sol: `2.png`
- Farmhouse / stall: texturi din Laboratory 6
- Backpack, nanosuit, rock, planet: texturi din modelele încărcate

### (1p) Umbrelor

Shadow mapping ca în Laboratorul 9 (FBO depth + `computeShadow`). Tasta **M** afișează depth map-ul.

### (0.5p) Animarea componentelor

**Globul (planet):** rotație continuă în jurul axei Y (`animAngle`).

### (3p) Fotorealism / complexitate / algoritmi

| Element | Unde / cum |
|---------|------------|
| Umbrelor | shadow map direcțional |
| Ceață | `exp(-(d·ρ)²)`, tasta B |
| Coliziuni | plan sol + AABB pe rock |
| Lumini | globală + locală + spot |
| Scenă | farmhouse, stall, nanosuit, backpack, rock, planet |

### (1p) Documentație

Acest fișier (`DOCUMENTATIE.md`).

---

## 5. Structura proiectului

- **`COURSE / LAB BOILERPLATE`** — schelet laborator
- **`PROJECT CODE`** — logica scenei

| Fișier | Rol |
|--------|-----|
| `main.cpp` | Scena, input, animații, randare pe 2 pase |
| `Camera.cpp` / `Camera.hpp` | Cameră Euler |
| `shaders/basic.*` | Iluminare + umbre + ceață |
| `objects/` | Modele și texturi (`objects/CREDITS.txt`) |

---

## 6. Plan scurt de prezentare (≈ 7 minute)

1. Temă + librării  
2. Cameră Euler + WASD/mouse  
3. Transformări pe ceainic  
4. Cele 3 lumini; J/L; V pentru spot  
5. Umbrelor (opțional M)  
6. Texturi + modurile 1–4  
7. Glob animat, ceață, coliziune  
8. Formule din curs în cod  

---

## 7. Formule din curs folosite

- Model: \( M = T \cdot R \cdot S \)
- View: `lookAt(eye, center, up)`
- Euler: \( R = R_y(\text{yaw}) \cdot R_x(\text{pitch}) \)
- Phong + atenuare punct/spot
- Shadow map + ceață exponențială
- Normală pe față (poligonal): \( N = \partial_x P \times \partial_y P \)
