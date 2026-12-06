# Documentație proiect SPG — Curte expozițională 3D

**Proiect:** `project_pg`  
**Tehnologii:** OpenGL 4.1, GLFW, GLEW, GLM  
**Repository:** https://github.com/tezla122/project_pg

---

## 1. Cuprins

1. Cuprins  
2. Prezentarea temei  
3. Scenariul  
   - 3.1. Descrierea scenei și a obiectelor  
   - 3.2. Funcționalități  
4. Detalii de implementare  
   - 4.1. Funcții și algoritmi  
     - 4.1.1. Soluții posibile  
     - 4.1.2. Motivarea abordării alese  
   - 4.2. Modelul grafic  
   - 4.3. Structuri de date  
   - 4.4. Ierarhia de clase  
5. Prezentarea interfeței grafice utilizator / manual de utilizare  
6. Concluzii și dezvoltări ulterioare  
7. Referințe  

---

## 2. Prezentarea temei

Scopul proiectului este realizarea unei **prezentări fotorealiste** a unei scene 3D interactive, folosind librăriile prezentate la laborator (OpenGL, GLFW, GLM etc.), conform cerințelor disciplinei de Sisteme de Procesare Grafică [1].

Utilizatorul controlează scena prin **tastatură** și **maus**: poate naviga cu o cameră bazată pe unghiuri Euler, poate transforma obiectul principal (ceainicul) și poate comuta între mai multe moduri de vizualizare și efecte (ceață, umbre, tipuri de lumină).

Tema aleasă — o **curte expozițională** — permite demonstrarea, într-un timp scurt de prezentare (5–10 minute), a următoarelor elemente din barem:

- vizualizare cu scalare, translație, rotație și mișcare a camerei;  
- cel puțin două tipuri de surse de lumină (direcțională, punctiformă, spot);  
- moduri solid / wireframe / poligonal / smooth;  
- mapare de texturi și materiale;  
- generare de umbre (shadow mapping);  
- animarea unei componente (globul);  
- efecte de atmosferă (ceață) și detecție simplă de coliziuni;  
- documentație obligatorie (prezentul document).

Implementarea pornește de la scheletul de laborator CGIS (ferestră, încărcare `.obj`, shadere Phong, shadow map) [1][2] și adaugă logica specifică scenei (comentarii `PROJECT CODE` vs. `COURSE / LAB BOILERPLATE`).

---

## 3. Scenariul

### 3.1. Descrierea scenei și a obiectelor

Scena reprezintă o **curte / platformă** pe care sunt așezate obiecte texturate, iluminate de un „soare” direcțional (cu umbre), o lumină locală caldă lângă stall și o lanternă spot atașată camerei.

| Obiect | Rol în scenă | Sursă / textură |
|--------|----------------|-----------------|
| **Ground** | Platforma (±10 pe XZ, `y = 0`) | laborator; `2.png` |
| **Teapot** | Obiectul principal, transformabil de utilizator | laborator; cărămidă `bricks2.jpg` / `bricks2_spec.jpg` |
| **Farmhouse** | Casă în spatele curții | laborator + textură Lab 6 `FarmhouseTexture.jpg` [1] |
| **Stall** | Stand / magazin pe partea dreaptă | laborator + `stall_texture.png` (Lab 6) |
| **Nanosuit** | Exponat „personaj” texturat | resurse laborator (nanosuit) |
| **Backpack** | Recuzită texturată lângă ceainic | LearnOpenGL [5] |
| **Rock** | Piatră texturată; obstacol pentru coliziune | LearnOpenGL [5] |
| **Planet (glob)** | Glob pe piatră, **animat** (rotație în jurul Y) | LearnOpenGL (`mars.png`) [5] |
| **Light cubes** | Marcaje vizuale pentru soare și lumina punctiformă | cub laborator |

Toate obiectele afișate folosesc **texturi reale** (nu culori solide de rezervă), pentru a respecta cerința de mapare a texturilor și de calitate vizuală [1][3].

### 3.2. Funcționalități

1. **Cameră** — mișcare WASD + sus/jos; privire cu mausul (yaw/pitch Euler); matrice view prin `lookAt` [2][4].  
2. **Transformări pe ceainic** — rotație (Q/E), scalare (R/F), translație (săgeți); modelul \(M = T \cdot R \cdot S\) [2].  
3. **Lumini**  
   - direcțională (soare), rotită cu J/L;  
   - punctiformă cu atenuare pătratică;  
   - spot (flashlight) pe cameră, con cu `cos` al unghiurilor [3][6].  
4. **Umbre** — shadow mapping pe două pase (depth map + scenă), ca în laboratorul de umbre [1][7].  
5. **Moduri de randare** — solid, wireframe, poligonal (flat), smooth.  
6. **Ceață** — amestec exponențial cu culoarea atmosferei, în funcție de distanța în eye space [3].  
7. **Animație** — globul se rotește continuu (`animAngle`).  
8. **Coliziuni** — cameră deasupra solului, în limitele platformei, plus AABB față de piatră.  
9. **Debug umbre** — tasta M afișează depth map-ul.

---

## 4. Detalii de implementare

### 4.1. Funcții și algoritmi

#### 4.1.1. Soluții posibile

Pentru câteva probleme centrale ale proiectului există mai multe variante cunoscute în literatură / curs:

| Problemă | Variante posibile |
|----------|-------------------|
| Orientarea camerei | Quaternioni; matrice look-at directă; **unghiuri Euler** (yaw/pitch) [2][4] |
| Iluminare | Gouraud pe vertex; **Phong per-fragment**; modele PBR |
| Surse de lumină | Doar direcțională; direcțională + punct; **direcțională + punct + spot** [6] |
| Umbre | Plan shadow (proiecție); shadow volumes; **shadow mapping** [7] |
| Flat vs smooth | `flat` qualifier în GLSL; **normale din `dFdx`/`dFdy`** pe fragment |
| Coliziuni | Separating Axis Theorem; mesh precis; **AABB + plan sol** (simplu) |

#### 4.1.2. Motivarea abordării alese

S-a optat pentru soluții **din materialul de curs/laborator**, ușor de explicat oral:

1. **Cameră Euler** — \(R = R_y(\text{yaw}) \cdot R_x(\text{pitch})\), aplicată pe vectorul forward implicit \((0,0,-1)\). Este exact tipul de transformare geometrică studiată la curs [2] și evită introducerea quaternionilor.  
2. **Phong per-fragment** — oferă highlight-uri mai corecte decât Gouraud și este deja în shaderele de laborator [1][3].  
3. **Trei tipuri de lumină** — acoperă baremul (globală, locală, spot) cu formule clasice de atenuare și con spot [6].  
4. **Shadow mapping** — reutilizează pipeline-ul din laboratorul de umbre (FBO depth, `lightSpaceTrMatrix`, comparare adâncime) [1][7], fără complexitatea umbrelor omnidirționale.  
5. **AABB** — suficient pentru demonstrație (piatră + sol), cost computațional neglijabil.  
6. **Scenă restrânsă, doar obiecte texturate** — se potrivește unei prezentări scurte, fără „zgomot” vizual de la modele fără hărți diffuse.

### 4.2. Modelul grafic

Pipeline-ul grafic urmează modelul clasic OpenGL modern [4][8]:

```
CPU (main.cpp)
  → încărcare mesh/texturi (Model3D / Mesh)
  → update camera, transformări, animație, coliziuni
  → Pass 1: depthMapShader → FBO shadow map (din perspectiva soarelui)
  → Pass 2: basic.vert / basic.frag → culoare finală
       • Phong (ambient + diffuse + specular)
       • × texturi diffuse / specular
       • × (1 − shadow) pentru soare
       • + punct + spot
       • ceață (opțional)
  → GLFW swap buffers
```

**Spații de coordonate** folosite [2][4]:

- **Model** — poziția vârfului în obiect (`model`);  
- **World** — după `model`;  
- **Eye / view** — după `view = lookAt(...)`;  
- **Clip** — după `projection` (perspectivă);  
- **Light space** — pentru umbre: `lightProjection * lightView` (ortografic pe direcția soarelui) [7].

**Matricea normalelor** este \(N = (V \cdot M)^{-T}\) (prin `inverseTranspose`), pentru a transforma corect normalele la iluminare [2][3].

### 4.3. Structuri de date

| Structură | Unde | Rol |
|-----------|------|-----|
| `gps::Vertex` | `Mesh.hpp` | poziție, normală, UV |
| `gps::Texture` | `Mesh.hpp` | id GL, tip (`diffuseTexture` / `specularTexture`), path |
| `gps::Material` | `Mesh.hpp` | ambient/diffuse/specular (din `.mtl`) |
| `gps::Buffers` | `Mesh.hpp` | VAO, VBO, EBO |
| `std::vector<Mesh>` | `Model3D` | sub-mesh-uri ale unui `.obj` |
| `pressedKeys[1024]` | `main.cpp` | stare tastatură |
| matrici `model/view/projection/normalMatrix` | `main.cpp` | transformări pe frame |
| FBO + `depthMapTexture` | `main.cpp` | shadow map 2048×2048 |
| `obstacleCenter` / `obstacleHalf` | `main.cpp` | AABB pentru coliziune |

Modelele 3D sunt fișiere **Wavefront OBJ + MTL**, încărcate cu `tiny_obj_loader`; texturile cu `stb_image` [1][5].

### 4.4. Ierarhia de clase

Proiectul folosește namespace-ul `gps` și o ierarhie **ușoară**, pe componente (nu moștenire adâncă):

```
gps::Window
    Create / Delete / getWindow / getWindowDimensions

gps::Shader
    loadShader(vert, frag) / useShaderProgram

gps::Camera
    getViewMatrix / move / rotate
    getPosition / setPosition / getFrontDirection / ...

gps::Mesh
    vertices, indices, textures
    Draw(Shader)

gps::Model3D
    LoadModel(path[, basePath])
    Draw(Shader)          → apelează Mesh::Draw pentru fiecare sub-mesh
    (intern) ReadOBJ, LoadTexture, ReadTextureFromFile
```

`main.cpp` orchestrează scena (nu este o clasă): inițializare, input, `drawObjects`, două pase de randare.  
Această organizare este cea din template-ul de laborator [1]: clară pentru studiu și pentru prezentare.

---

## 5. Prezentarea interfeței grafice utilizator / manual de utilizare

### 5.1. Compilare și rulare

```bat
cd project_pg
build.bat
build\OpenGL_Project_PG.exe
```

Cerințe: MSYS2/MinGW cu pachetele `glfw3`, `glew`, `glm` (aceeași configurație ca la laboratoare) [1].

### 5.2. Controale

| Tastă / acțiune | Efect |
|-----------------|--------|
| **WASD** | Mișcare cameră pe plan orizontal |
| **Mouse** | Privire (Euler yaw / pitch) |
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
| **V** | Spot (flashlight) on/off |
| **C** | Coliziuni on/off |
| **M** | Afișare shadow depth map |
| **Esc** | Ieșire |

Cursorul este dezactivat (`GLFW_CURSOR_DISABLED`) pentru control fluid cu mausul [8].

### 5.3. Sugestie de demonstrare (≈ 7 minute)

1. Prezentare temă + librării.  
2. Navigare cameră (WASD + mouse).  
3. Transformări pe ceainic.  
4. Lumini: J/L (soare/umbre), apropiere de stall (punct), V (spot).  
5. Moduri 1–4; texturi pe casă/stall/ceainic.  
6. Ceață (B), glob animat, coliziune cu piatra (C).  
7. Opțional M pentru depth map; concluzii.

---

## 6. Concluzii și dezvoltări ulterioare

Proiectul demonstrează o scenă 3D **interactivă și texturată**, construită pe stack-ul de laborator, cu iluminare multiplă, umbre, ceață, animație și coliziuni simple — suficiente pentru o prezentare clară raportată la barem [1].

**Limitări actuale:** umbre doar pentru lumina direcțională; coliziuni AABB (nu pe mesh); fără PBR / normal mapping activ în shader (bump-ul farmhouse există pe disc, dar nu e eșantionat în `basic.frag`).

**Dezvoltări ulterioare posibile:**

- soft shadows (PCF) [7];  
- normal mapping pe farmhouse;  
- mai multe obiecte animate (ex. pale / uși);  
- skybox;  
- încărcare scenă din fișier de configurare (poziții/scale).

---

## 7. Referințe

> Referințele sunt citate în text prin numere între paranteze drepte, ex. [1], [2].

[1] Materiale de laborator și curs SPG / CGIS — *Laboratory work 2–10*, *02_Math_RO*, *03-Transformări geometrice*, *04-Modele 3D*, *04-Transformări speciale*, *06-Texturare*, *07-Shading* (folder `docs/curs_pg` din proiect).  

[2] Curs SPG — transformări geometrice și transformări speciale (matrice model/view/projection, Euler, `lookAt`).  

[3] Curs SPG — texturare și shading (Phong: ambient, diffuse, specular; materiale; ceață ca efect de adâncime).  

[4] E. Angel, D. Shreiner — *Interactive Computer Graphics: A Top-Down Approach with Shader-Based OpenGL* (capitole despre pipeline, cameră, iluminare).  

[5] J. de Vries — *LearnOpenGL*, resurse modele (`backpack`, `rock`, `planet`) și tutoriale de iluminare / shadere: https://learnopengl.com  

[6] OpenGL Wiki / LearnOpenGL — *Light casters* (directional, point attenuation \(1/(K_c+K_l d+K_q d^2)\), spotlight cutoff).  

[7] Laborator umbre SPG + bibliografie shadow mapping (Williams, 1978 — *Casting Curved Shadows on Curved Surfaces*; variante practice FBO depth).  

[8] GLFW Documentation — windowing, input, cursor modes: https://www.glfw.org/docs/latest/  

[9] GLEW / GLM — extensii OpenGL și matematică pe matrici/vectori folosite în proiect: https://glm.g-truc.net  

[10] Repository proiect: https://github.com/tezla122/project_pg  
