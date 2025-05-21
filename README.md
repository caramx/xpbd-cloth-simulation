[![Review Assignment Due Date](https://classroom.github.com/assets/deadline-readme-button-22041afd0340ce965d47ae6ef1cefeee28c7c493a6346c4f15d667ab976d596c.svg)](https://classroom.github.com/a/hhQzWvz6)

# Cara Mannix CFGAA Assignment
>s5625592

## Cloth Simulation

### Introduction

This project demonstrates a cloth simulation with real time features of wind adjustment, object and hanging status. It uses Extended Position Based Dynamics, Spatial Hashing, Substepping, and concept of applying maximal velocity as its core concepts. 

## Research
In my research for constructing a cloth simulation, the most valuable were the findings of Matthias Müller examining Extended Position Based Dynamics (XPBD) and self-collision methods. These make up my mathematical base and were therefore influential in my code design and structure. Müller highlighted drawbacks of Force, Impulse and Positon Based Dynamics and presenting XPBD as a more successful method with the implementation of compliance and scaling by the timestep. 

> References [Müller on Cloth Self-Collisions](https://matthias-research.github.io/pages/tenMinutePhysics/15-selfCollision.pdf)   &    [Müller on XPBD](https://matthias-research.github.io/pages/tenMinutePhysics/09-xpbd.pdf)

Matthew Fisher offers very similar research, such as  applying 'maximal stretch'  his theory he was crucial to some error solving, where my cloth intersected with my objects and itself despite me applying what appeared to be correct equations. His anaolgy describing cloth-cloth collisions expaining 'we can set the radius of a marble larger than the distance between two vertices', something I thought would not was allowed to occur. Previuosly setting my particvle radius to be at maximum half of the distance and not wanting spacing distances too large restricted my visual outcome. See image below. Making my m_clothThickness larger than m_spacing/2 dractically reduced self and object intersections, see below also. 

> Reference [Matthew Fisher on Cloth Collisions]( https://graphics.stanford.edu/~mdfisher/cloth.html)

![Screenshot from 2025-05-20 22-30-43](https://github.com/user-attachments/assets/0edd22bd-e740-4ddc-93b2-144e1abed5e4)

![Screenshot from 2025-05-20 22-39-54](https://github.com/user-attachments/assets/661ba7b0-4cdf-4f84-91ca-86db0f7ce29d)

David Baraff and Andrew Witkin'  offers cloth - cloth collision seperation solution of applying repulsive forces to the vertices of two cloth areas 'too close'. Matthias amd Mtthew agree to move particles directly opposed to force integration, resolving constraints in position space opposed to velocities, accelerations and forces.

> Reference [D.Baraff and A. Witkin on Cloth Self-Collision](http://www.cs.cmu.edu/~baraff/papers/sig98.pdf)

Another solution was collision prediction and velocity based correction. This idea resolves around a 'timejump', working out collisions that will occur and going back changing magnitudes and velocities to ensure they do not, but this was underlined as very time consuming.

This article by Carmen Cincotti again utilises Mullers XPBD logic, however was useful explaining it in more descriptive steps. For example the  photos below shows he explains the usage of dcoll​=min(2rp​,drest​) to avoid a jerky simulation.

![image](https://github.com/user-attachments/assets/8ae40c8b-cc44-40a7-9581-1bce57998287)

Furthermore, he provides psuedocode for the Verlet Integration of each particle to calculate velocities. 

v1​=(x1​−p1​)/h
v2​=(x2​−p2​)/h

vavg​=(v1​−v2​)/2

Δv1​=vavg​−v1​
Δv2​=vavg​−v2

x1​←x1​+(d∗Δv1​)∗h
x2​←x2​+(d∗Δv2​)∗h

> Reference [Carmen Cincotti on Cloth Self-Collisions ](https://carmencincotti.com/2022-11-21/cloth-self-collisions/)

#### Design and Code Structure

My Classes are:

`Cloth:` Manages mesh initilisation, implements physics and handles collision 

`Constraints:` Builds constraints between verticies and solves constraints on run time

`Hash:` Creates a spatial Hash to enable efficient neighbour searching 

`MainWindow:` Manages the Qt GUI and connects UI elements to simulation and rendering functions

`Torus:` Uses NGLS VAOPrimitives code, and generates the geometry for a 3D torus shape and uploads it to the GPU and returns triangle data

`NGLScene:` Acts as the primary OpenGL rendering and simulation handler for a cloth simulation application with PBR (Physically-Based Rendering) lighting

`NGLSCeneMouseControls:`This code handles mouse interaction for the NGLScene class, enabling user-driven camera control

#### Key formula and algorithms

A key concept of XPBD=

- Adding compliances to constraints. The lower the compliance the stiffer the constraint. Following Mullers guide, my compliances are bending= 1.0f, stretch = 0.0f, shear = 0.0001.

- Lagrange multiplier for correction amount

 λ -  αlpha =dt^2 / compliance   

- Gauss-Seidel over Jacobi Solver, meaning my constraints are solved sequentially and iteratively. So my code immediately applies the  correction scalar to particle positions before moving to the next constraint.

These are represented in the solveConstraints() function as:

`auto C = mag - m_restLengths[i];`

`auto alpha = m_complianceArr[i] / subDT2;`

`auto correctionS = -C/(alpha + w);`

w represents inverse mass 

- Velocities are updated after constraints adjust positions

##### Spatial Hashing

To efficiently find neighboring particles and reduce the computational cost I opted for spatial hashing, for speed and scalability.

Approach:
1. The spatial hash grid `m_hash` is initialized using `m_spacing` to determine cell size.
2. Build hash every simulation step, inseting all particles into the hash grid.
3. Then query all nearby particle pairs within `maxDist` and store adjacency info in `m_pFirstAdjId` and `m_pAdjIds`
4. In Cloth `solveCollisions()`, use this info to iterate through these adjacency lists to resolve self-collisions between nearby particles.
  
![spatial_hash_10_nn4gqx](https://github.com/user-attachments/assets/20155f01-9156-4513-8b21-58f338d886aa)

> Reference [Carmen Cincotti on Spatial Hashing](https://carmencincotti.com/2022-10-31/spatial-hash-maps-part-one/)



> Reference [Müller on Spatial Hashing](https://matthias-research.github.io/pages/tenMinutePhysics/11-hashing.pdf)

---
##### Applying Wind

Aerodynamic Forces

The equation below is the quadratic drag force model that my wind function is based on. I implemented a simplified version of this, omitting the drag coefficient `Cd` and air density `ρ`. Despite these omissions, the wind still produces believable visuals.

![20250521_031041000_iOS](https://github.com/user-attachments/assets/2d4661a8-1a63-4481-903f-12cf43b3d9d9)


Key concept consist of generating a wind force and projecting it onto the direction the triangle is facing. The orientation and area of the triangle therefore determines the magnitude and direction of the applied force.

1. Scale wind based on cloth thickness
2. Calulate face normals
3. Compute triangle face normals, for aerodynamic drag calculation
4. Calculate Triangle Area and Normal
5. Compute Relative Wind Velocity
6. Project Wind onto the Face Normal
7. Apply Wind Force if trianagle is facing the the Wind
8. Calculate a force vector proportional to area and exposure.
9. Distribute the Force to each vertice

   
![Screenshot from 2025-05-21 01-57-59](https://github.com/user-attachments/assets/ac228841-8bb3-4df7-b37f-931ed476d5dd)

---
##### Problems

- Curling sides of cloth as demonstrated below. The error resulted from in correct indexing of arrays.
![Screenshot from 2025-05-20 14-27-44](https://github.com/user-attachments/assets/3f3d8982-138a-4dbf-abdc-52b3ddd4e0e2)

- Cloth self-collisons
As explained previously a low cloth thickness ccaused lots of self collisions, while increasing thickness helped, it didn completely remove all 'flickers' of mesh. Furthermor it slowed down the framerate, so this is an improvement to look at further.

- Torus Collisons
I replicated NGL VAOPrimatives function to create the Torus VAO, adapting it to include functionality of storing triangle geometry of the torus on the CPU side, in `m_torusTrinagles`, using this for collison detection. 

Initally tried a per triangle collision detection which was too slow so I attempted to use my original infratsucure creating a new hash instance to create and hold hashing data for the torus collisions. Some interaction did occur initally, the cloth seeming to and bulbe in random places, however experimenting with solutions was not yet successful so I have removed it from the run time.
    
    `std::vector<std::array<Vec3, 3>> m_torusTriangles;
    ngl::Transformation m_torusTriTransform;
    m_torusTriTransform.setRotation(0.0f, 0.0f, 0.0f);
    m_torusTriTransform.setPosition(0.0f, 0.0f, 0.0f);
    ngl::Mat4 transformMatrix = m_torusTriTransform.getMatrix();
    for (size_t i = 0; i < data.size(); i += 3)
    {
        Vec3 v0(data[i].x, data[i].y, data[i].z);
        Vec3 v1(data[i + 1].x, data[i + 1].y, data[i + 1].z);
        Vec3 v2(data[i + 2].x, data[i + 2].y, data[i + 2].z);
        v0 = transformMatrix * v0;
        v1 = transformMatrix * v1;
        v2 = transformMatrix * v2;
        m_torusTriangles.push_back({v0, v2, v1});
    }
    createVAO(_name, data, GL_TRIANGLES);
    return m_torusTriangles;`

##### Code evolution
[Screencast from 21-05-25 01:51:21.webm](https://github.com/user-attachments/assets/f7375529-4495-48ff-86a0-0606149c04e5)

[Screencast from 21-05-25 01:53:45.webm](https://github.com/user-attachments/assets/840366f0-7e12-46a2-b687-1eeee6b83226)

[Screencast from 21-05-25 01:48:43.webm](https://github.com/user-attachments/assets/0e8ce3e5-5e39-46b2-a37c-63511540cb95)

[Screencast from 21-05-25 01:54:24.webm](https://github.com/user-attachments/assets/564efd35-04cd-4551-a90c-ec65c514ff0d)

[Screencast from 21-05-25 01:55:44.webm](https://github.com/user-attachments/assets/282989d6-870b-4db7-94ed-c716cf0c1828)


1. Grid of Particles falling to gravity
2. Floor collisions
3. PBR shaders 
4. XBPD and self collisions
5. Object collisions
6. Qt addition
7. Reset function and functions to enable User and UI communication
8. Wind
9. Hanging Cloth
10. Wind Coontrols
   
My code reached its most significant evolution with the addition of Qt buttons, signals, and slots. Most parameters are now collected in Cloth.cpp using getter and setter functions connected to the UI, or used directly in NGLScene. This changed my code design by adding a lot more small funcitons and member variables. I tried to minimise function build up using signal gather functions. For example, the getPBR() function in MainWindow.cpp gathers all the PBR parameters from the spin boxes in the UI and passes them to updatePBR(), which initializes the PBR members of the NGLScene class used in paintGL(), so not to need a funciton for each.  

##### Reflection 

As my first C++, OpenGL and Qt project there are many aspects I am very happy with. Especially visually the real time implementation and toggling of wind direction, strength and hanging of the cloth. However, there are a few things id improve in my work flow and also in my outcome. The addition of Qt UI window to my code massively altered my workflow and also code design. Being able to see parameter value impact in real time sped up error handling. In the example above of discovering my cloth-cloth collisions was being limited by my small cloth thickness value, being able to add this button and see what value was suitable was very helpful. Therefore, in reflection I would set up my UI controls and slots a lot sooner in my to reduce code alterations and help with understanding parameter changes. Furthermore, managing the transfer of data such as the size _numParticles and _numX and _numY with more consideration would have prevented a time consuming error it resulted in with my cloth edges curling. 

##### Future imporvments to the simulation 

1. Improve self - collision detection
2. Add lift or turbulence effects to wind
3. Add a grabber for the user in real time move the cloth
4. Correctly implement the Torus and other object collisions


##### CODE REFERENCES 

- My code was remodelled from the base code of Jon Macey's 'ParticleSOA', and keeps the code for mouse and keyboard controls and lighting set up.
- The Implementation and code for function `closestPointOnTriangle()`was produced by Microsoft Copilot

- [ParticleSOA by Jon Macey](https://github.com/NCCA/labcode-jmacey-2/tree/main/ParticleSOA)
- [NGL Graphics Library](http://nccastaff.bournemouth.ac.uk/jmacey/GraphicsLib/index.html)
- [PBR shaders used VAOPrimatives by Jon Macey](https://github.com/NCCA/VAOPrimitives/tree/main/shaders)
- [closestPointOnTriangle() by Microsoft Copilot](https://copilot.microsoft.com/)
 










