# Documentatie proiect SPG — Cabana in padure (Cottage in the Woods)

Proiect: project_pg
Tehnologii: OpenGL 4.1, GLFW, GLEW, GLM
Repository: https://github.com/tezla122/project_pg


## 1. Cuprins

1. Cuprins
2. Prezentarea temei
3. Scenariul
   3.1. Descrierea scenei si a obiectelor
   3.2. Functionalitati
4. Detalii de implementare
   4.1. Functii si algoritmi
      4.1.1. Solutii posibile
      4.1.2. Motivarea abordarii alese
   4.2. Modelul grafic
   4.3. Structuri de date
   4.4. Ierarhia de clase
5. Prezentarea interfetei grafice utilizator / manual de utilizare
6. Concluzii si dezvoltari ulterioare
7. Referinte


## 2. Prezentarea temei

Scopul proiectului este realizarea unei prezentari fotorealiste a unei scene 3D interactive, folosind librariile prezentate la laborator (OpenGL, GLFW, GLM etc.), conform cerintelor disciplinei Sisteme de Procesare Grafica [1].

Utilizatorul controleaza scena prin tastatura si maus: poate naviga cu o camera bazata pe unghiuri Euler, poate transforma obiectul principal (ceainicul) si poate comuta intre mai multe moduri de vizualizare si efecte (ceata, umbre, tipuri de lumina).

Tema aleasa — o cabana intr-o poiana din padure — permite demonstrarea, intr-un timp scurt de prezentare (5–10 minute), a urmatoarelor elemente din barem:

- vizualizare cu scalare, translatare, rotatie si miscare a camerei;
- cel putin doua tipuri de surse de lumina (directionala, punctiforma, spot);
- moduri solid / wireframe / poligonal / smooth;
- mapare de texturi si materiale;
- generare de umbre (shadow mapping);
- animarea unor componente (balansul copacilor, ciupercile);
- efecte de atmosfera (ceata) si detectie simpla de coliziuni;
- documentatie obligatorie (prezentul document).

Implementarea porneste de la scheletul de laborator CGIS (fereastra, incarcare .obj, shadere Phong, shadow map) [1][2] si adauga logica specifica scenei. In cod, sectiunile sunt marcate cu PROJECT CODE versus COURSE / LAB BOILERPLATE.


## 3. Scenariul

### 3.1. Descrierea scenei si a obiectelor

Scena reprezinta o poiana / platforma pe care se afla o cabana, un ceainic interactabil, elemente de padure (copaci, tufe, busteni, pietre, ciuperci) si marcaje vizuale pentru lumini. Iluminarea combina un soare directional (cu umbre), o lampa punctiforma calda langa usa cabanei si o lanterna spot atasata camerei.

Obiectele principale din scena sunt:

- Ground — platforma / solul poienii; model de laborator, scalat pe XZ.
- Teapot — obiectul principal, transformabil de utilizator (rotatie, scalare, translatare); texturi diffuse / specular.
- Cottage — cabana in centrul poienii; model + texturi din resursele scenei.
- Copaci (pine tall / medium / small, birch, round tree, dead tree) — inel de instante in jurul poienii, cu animatie usoara de vant.
- Bush, stump, log, mossy rock, rock large, mushrooms — props de padure pentru atmosfera.
- Light cubes — cuburi-marcaj pentru soare si pentru lumina punctiforma (vizualizare pozitie sursa).
- Screen quad — dreptunghi fullscreen folosit doar in modul debug al depth map-ului (tasta M).

Toate obiectele afisate folosesc texturi reale (nu doar culori solide), pentru a respecta cerinta de mapare a texturilor si de calitate vizuala [1][3].


### 3.2. Functionalitati

1. Camera — miscare WASD pe plan orizontal + Space/Ctrl pentru sus/jos; privire cu mausul (yaw/pitch Euler); matrice view prin lookAt [2][4].
2. Transformari pe ceainic — rotatie (Q/E), scalare (R/F), translatare (sageți); modelul se construieste ca M = T * R * S [2].
3. Lumini:
   - directionala (soare), rotita cu J/L si cu drift automat pentru prezentare;
   - punctiforma cu atenuare patratica, pozitionata ca lampa de veranda;
   - spot (flashlight) pe camera, con cu cos al unghiurilor interior/exterior [3][6].
4. Umbre — shadow mapping pe doua pase (depth map + scena), ca in laboratorul de umbre [1][7].
5. Moduri de randare — solid, wireframe, poligonal (flat), smooth.
6. Ceata — amestec exponential cu culoarea atmosferei, in functie de distanta in eye space [3].
7. Animatie — balansul copacilor (sway pe Z) si bob vertical pentru ciuperci, pe baza lui animTime.
8. Coliziuni — camera deasupra solului, in limitele platformei, plus AABB fata de cabana.
9. Debug umbre — tasta M afiseaza depth map-ul pe un screen quad.


## 4. Detalii de implementare

### 4.1. Functii si algoritmi

#### 4.1.1. Solutii posibile

Pentru cateva probleme centrale ale proiectului exista mai multe variante cunoscute in literatura / curs:

Orientarea camerei: quaternioni; matrice look-at directa; unghiuri Euler (yaw/pitch) [2][4].

Iluminare: Gouraud pe vertex; Phong per-fragment; modele PBR.

Surse de lumina: doar directionala; directionala + punct; directionala + punct + spot [6].

Umbre: plan shadow (proiectie); shadow volumes; shadow mapping [7].

Flat vs smooth: qualifier flat in GLSL; normale reconstruite din dFdx / dFdy pe fragment.

Coliziuni: Separating Axis Theorem; mesh precis; AABB + plan sol (simplu).


#### 4.1.2. Motivarea abordarii alese

S-a optat pentru solutii din materialul de curs/laborator, usor de explicat oral:

1. Camera Euler — R = Ry(yaw) * Rx(pitch), aplicata pe vectorul forward implicit (0, 0, -1). Este tipul de transformare geometrica studiata la curs [2] si evita introducerea quaternionilor. Miscare WASD pe planul XZ (front.y = 0) ca utilizatorul sa nu zboare odata cu privirea.
2. Phong per-fragment — ofera highlight-uri mai corecte decat Gouraud si este deja in shaderele de laborator [1][3].
3. Trei tipuri de lumina — acopera baremul (globala, locala, spot) cu formule clasice de atenuare 1/(Kc + Kl*d + Kq*d^2) si con spot [6].
4. Shadow mapping — reutilizeaza pipeline-ul din laboratorul de umbre (FBO depth, lightSpaceTrMatrix, comparare adancime) [1][7], fara complexitatea umbrelor omnidirectionale. Parametrii ortho si distanta luminii sunt adaptati pentru scena mare (cabana + padure).
5. Flat shading prin dFdx/dFdy — permite modul poligonal fara a schimba mesh-ul sau a folosi qualifier flat pe normale interpolate.
6. AABB pe cabana — suficient pentru demonstratie, cost computational neglijabil.
7. Scena restransa, doar obiecte texturate — se potriveste unei prezentari scurte, cu un mesaj vizual clar (padure + cabana).


### 4.2. Modelul grafic

Pipeline-ul grafic urmeaza modelul clasic OpenGL modern [4][8]:

CPU (main.cpp)
  -> incarcare mesh/texturi (Model3D / Mesh)
  -> update camera, transformari, animatie, coliziuni
  -> Pass 1: depthMapShader -> FBO shadow map (din perspectiva soarelui)
  -> Pass 2: basic.vert / basic.frag -> culoare finala
       - Phong (ambient + diffuse + specular)
       - x texturi diffuse / specular
       - x (1 - shadow) pentru soare
       - + punct + spot
       - ceata (optional)
  -> marcaje lightCube (soare + lampa)
  -> GLFW swap buffers

Spatii de coordonate folosite [2][4]:

- Model — pozitia varfului in obiect (matricea model);
- World — dupa model;
- Eye / view — dupa view = lookAt(...);
- Clip — dupa projection (perspectiva);
- Light space — pentru umbre: lightProjection * lightView (ortografic pe directia soarelui) [7].

Matricea normalelor este N = (V * M)^(-T) (prin inverseTranspose), pentru a transforma corect normalele la iluminare [2][3].

Functia computeLightSpaceTrMatrix() construieste doar transformarea luminii: lookAt de-a lungul directiei soarelui si ortho pe frustum-ul de umbre. Vizualizarea la tasta M nu muta camera utilizatorului; afiseaza textura depth generata din perspectiva luminii.


### 4.3. Structuri de date

Structurile principale folosite in proiect:

- gps::Vertex (Mesh.hpp) — pozitie, normala, UV.
- gps::Texture (Mesh.hpp) — id GL, tip (diffuseTexture / specularTexture), path.
- gps::Material (Mesh.hpp) — ambient / diffuse / specular (din .mtl).
- gps::Buffers (Mesh.hpp) — VAO, VBO, EBO.
- std::vector de Mesh in Model3D — sub-mesh-urile unui .obj.
- TreeInstance — pointer la model, pozitie, yaw, scale, swayPhase pentru instantele de copaci.
- pressedKeys[1024] (main.cpp) — stare tastatura pentru miscare continua.
- matrici model / view / projection / normalMatrix / lightRotation (main.cpp) — transformari pe frame.
- FBO + depthMapTexture (main.cpp) — shadow map 2048 x 2048.
- cottageCenter / cottageHalf (main.cpp) — AABB pentru coliziunea cu cabana.

Modelele 3D sunt fisiere Wavefront OBJ + MTL, incarcate cu tiny_obj_loader; texturile cu stb_image [1][5].


### 4.4. Ierarhia de clase

Proiectul foloseste namespace-ul gps si o ierarhie usoara, pe componente (nu mostenire adanca):

gps::Window
  - Create / Delete / getWindow / getWindowDimensions

gps::Shader
  - loadShader(vert, frag) / useShaderProgram

gps::Camera
  - getViewMatrix / move / rotate
  - getPosition / setPosition / getFrontDirection / ...

gps::Mesh
  - vertices, indices, textures
  - Draw(Shader)

gps::Model3D
  - LoadModel(path[, basePath])
  - Draw(Shader) — apeleaza Mesh::Draw pentru fiecare sub-mesh
  - intern: ReadOBJ, LoadTexture, ReadTextureFromFile

main.cpp orchestreaza scena (nu este o clasa): initializare, input, drawObjects, doua pase de randare, uploadFrameUniforms, resolveCameraCollision.
Aceasta organizare este cea din template-ul de laborator [1]: clara pentru studiu si pentru prezentare.


## 5. Prezentarea interfetei grafice utilizator / manual de utilizare

### 5.1. Compilare si rulare

Exemplu de rulare (configuratie tipica de laborator):

cd project_pg
build.bat
build\OpenGL_Project_PG.exe

Cerinte: MSYS2/MinGW cu pachetele glfw3, glew, glm (aceeasi configuratie ca la laboratoare) [1]. Alternativ, proiectul poate fi construit cu CMake pe Linux.


### 5.2. Controale

- WASD — miscare camera pe plan orizontal
- Mouse — privire (Euler yaw / pitch)
- Space / Ctrl — sus / jos
- Q / E — rotatie ceainic
- R / F — scalare ceainic
- Sageți — translatare ceainic
- J / L — rotatie soare (directia umbrelor)
- 1 — solid + smooth
- 2 — wireframe
- 3 — poligonal (flat shading)
- 4 — smooth
- B — ceata on/off
- V — spot (flashlight) on/off
- C — coliziuni on/off
- M — afisare shadow depth map
- Esc — iesire

Cursorul este dezactivat (GLFW_CURSOR_DISABLED) pentru control fluid cu mausul [8].


### 5.3. Sugestie de demonstrare (aprox. 7 minute)

1. Prezentare tema + librarii.
2. Navigare camera (WASD + mouse).
3. Transformari pe ceainic.
4. Lumini: J/L (soare/umbre), apropiere de lampa de pe veranda (punct), V (spot).
5. Moduri 1–4; texturi pe cabana / sol / ceainic / padure.
6. Ceata (B), animatie copaci/ciuperci, coliziune cu cabana (C).
7. Optional M pentru depth map; concluzii.


## 6. Concluzii si dezvoltari ulterioare

Proiectul demonstreaza o scena 3D interactiva si texturata, construita pe stack-ul de laborator, cu iluminare multipla, umbre, ceata, animatie si coliziuni simple — suficiente pentru o prezentare clara raportata la barem [1].

Limitari actuale: umbre doar pentru lumina directionala; coliziuni AABB (nu pe mesh); fara PBR / normal mapping activ in shader.

Dezvoltari ulterioare posibile:

- soft shadows (PCF) [7];
- normal mapping pe materiale de padure / cabana;
- mai multe obiecte animate (usi, fum, fauna);
- skybox;
- incarcare scena din fisier de configurare (pozitii / scale pentru TreeInstance).


## 7. Referinte

Referintele sunt citate in text prin numere intre paranteze drepte, ex. [1], [2].

[1] Materiale de laborator si curs SPG / CGIS — Laboratory work 2–10, 02_Math_RO, 03-Transformari geometrice, 04-Modele 3D, 04-Transformari speciale, 06-Texturare, 07-Shading (folder docs/curs_pg din proiect).

[2] Curs SPG — transformari geometrice si transformari speciale (matrice model/view/projection, Euler, lookAt).

[3] Curs SPG — texturare si shading (Phong: ambient, diffuse, specular; materiale; ceata ca efect de adancime).

[4] E. Angel, D. Shreiner — Interactive Computer Graphics: A Top-Down Approach with Shader-Based OpenGL (capitole despre pipeline, camera, iluminare).

[5] J. de Vries — LearnOpenGL, resurse modele si tutoriale de iluminare / shadere: https://learnopengl.com

[6] OpenGL Wiki / LearnOpenGL — Light casters (directional, point attenuation 1/(Kc+Kl*d+Kq*d^2), spotlight cutoff).

[7] Laborator umbre SPG (Laboratory work 9) + bibliografie shadow mapping (Williams, 1978 — Casting Curved Shadows on Curved Surfaces; variante practice FBO depth).

[8] GLFW Documentation — windowing, input, cursor modes: https://www.glfw.org/docs/latest/

[9] GLEW / GLM — extensii OpenGL si matematica pe matrici/vectori folosite in proiect: https://glm.g-truc.net

[10] Repository proiect: https://github.com/tezla122/project_pg
