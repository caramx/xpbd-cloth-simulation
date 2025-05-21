[![Review Assignment Due Date](https://classroom.github.com/assets/deadline-readme-button-22041afd0340ce965d47ae6ef1cefeee28c7c493a6346c4f15d667ab976d596c.svg)](https://classroom.github.com/a/hhQzWvz6)

PLEASE USE FILES IN "CLOTHSIMQT" and not any other files.

# Cara Mannix CFGAA Assignment
>s5625592

## Cloth Simulation

### Introduction

This project demonstrates a cloth simulation with real time features of wind adjustment, object and hanging status. It uses Extended Position Based Dynamics, Spatial Hashing, Substepping, and concept of applying maximal velocity as its core concepts. 

---
## Research
In my research for constructing a cloth simulation, the most valuable were the findings of Matthias Müller examining Extended Position Based Dynamics (XPBD) and self-collision methods. These make up my mathematical base and were therefore influential in my code design and structure. Müller highlighted drawbacks of Force, Impulse and Positon Based Dynamics and presenting XPBD as a more successful method with the implementation of compliance and scaling by the timestep. 

> References [Müller on Cloth Self-Collisions](https://matthias-research.github.io/pages/tenMinutePhysics/15-selfCollision.pdf)   &    [Müller on XPBD](https://matthias-research.github.io/pages/tenMinutePhysics/09-xpbd.pdf)
> 
Matthew Fisher presents closely related research, including the idea of applying a "maximal stretch." His work was especially helpful in troubleshooting issues where my cloth intersected both itself and other objects, despite my implementation of what seemed to be the correct equations. One useful analogy he offered was in cloth-cloth collisions: "we can set the radius of a marble larger than the distance between two vertices" something I initially thought wasn’t valid. Previously, I had constrained my particle radius to be at most half the spacing between vertices, and avoided increasing spacing too much for visual reasons. However, increasing `m_clothThickness` to be greater than ` m_spacing / 2 ` significantly reduced both self-collisions and object intersections, as demonstrated in the images below.

> Reference [Matthew Fisher on Cloth Collisions]( https://graphics.stanford.edu/~mdfisher/cloth.html)

![Screenshot from 2025-05-20 22-30-43](https://github.com/user-attachments/assets/0edd22bd-e740-4ddc-93b2-144e1abed5e4)

![Screenshot from 2025-05-20 22-39-54](https://github.com/user-attachments/assets/661ba7b0-4cdf-4f84-91ca-86db0f7ce29d)

David Baraff and Andrew Witkin propose a cloth–cloth collision separation solution by applying repulsive forces to the vertices of cloth areas that are too close together. Matthias Müller and Matthew Fisher, however, advocate for directly moving particles in opposition to the collision, resolving constraints in position space rather than using velocities, accelerations, or forces.

> Reference [D.Baraff and A. Witkin on Cloth Self-Collision](http://www.cs.cmu.edu/~baraff/papers/sig98.pdf)

Another solution involves collision prediction and velocity-based correction. This approach revolves around a "time jump", of predicting future collisions and then adjusting magnitudes and velocities in advance to prevent them. However, this method is noted as being very time-consuming.

Carmen Cincotti also utilizes Müller’s XPBD framework but presents it with more descriptive, step-by-step explanations. For example, as shown in the photos below, he explains the use of the equation `d_coll = min(2r_p, d_rest)` to avoid a jerky simulation.

![image](https://github.com/user-attachments/assets/8ae40c8b-cc44-40a7-9581-1bce57998287)

Furthermore, he provides psuedocode for the Verlet Integration of each particle to calculate velocities. 

`v1​=(x1​−p1​)/h`
`v2​=(x2​−p2​)/h`

`vavg​=(v1​−v2​)/2`

`Δv1​=vavg​−v1​`
`Δv2​=vavg​−v2`

`x1​←x1​+(d∗Δv1​)∗h`
`x2​←x2​+(d∗Δv2​)∗h`

> Reference [Carmen Cincotti on Cloth Self-Collisions ](https://carmencincotti.com/2022-11-21/cloth-self-collisions/)

---
#### Design and Code Structure

My Classes are:

`Cloth:` Manages mesh initilisation, implements physics and handles collision 

`Constraints:` Builds constraints between verticies and solves constraints on run time

`Hash:` Creates a spatial Hash to enable efficient neighbour searching 

`MainWindow:` Manages the Qt GUI and connects UI elements to simulation and rendering functions

`Torus:` Uses NGLS VAOPrimitives code, and generates the geometry for a 3D torus shape and uploads it to the GPU and returns triangle data

`NGLScene:` Acts as the primary OpenGL rendering and simulation handler for a cloth simulation application with PBR (Physically-Based Rendering) lighting

`NGLSCeneMouseControls:`This code handles mouse interaction for the NGLScene class, enabling user-driven camera control

---
#### Key formula 

A key concept of XPBD=

- Adding compliances to constraints. The lower the compliance the stiffer the constraint. Following Mullers guide, my compliances are: bending= 1.0f, stretch = 0.0f, shear = 0.0001.

- Lagrange multiplier for correction amount

 λ -  αlpha =dt^2 / compliance   

These are represented in the solveConstraints() function as:

`auto C = mag - m_restLengths[i];`

`auto alpha = m_complianceArr[i] / subDT2;`

`auto correctionS = -C/(alpha + w);`

w represents inverse mass 

- Gauss-Seidel over Jacobi Solver, meaning my constraints are solved sequentially and iteratively. So my code immediately applies the  correction scalar to particle positions before moving to the next constraint.

- Velocities are updated after constraints adjust positions
---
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
As explained previously, a low cloth thickness caused frequent self-collisions. Increasing the thickness helped reduce these issues, but did not completely eliminate occasional "flickers" in the mesh. Furthermore, the increased thickness negatively impacted the framerate. This remains an area for further improvement.

- Torus Collisons
I replicated the NGL::VAOPrimitives function to create the Torus VAO, adapting it to also store the torus's triangle geometry on the CPU side in m_torusTriangles, which I use for collision detection.

Initially, I attempted per-triangle collision detection, but it was too slow. To improve performance, I reused my existing infrastructure by creating a new spatial hash instance to hold collision data for the torus. While some interaction occurred, the cloth appeared to stick and bulge in random places on the torus . None of the solutions I experimented with were fully successful. I therefore have removed this from the runtime for now.
    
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
---
##### Code evolution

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
   
My code reached its most significant evolution with the addition of Qt buttons, signals, and slots. Most parameters are now gathered in Cloth.cpp using getter and setter functions connected to the UI, or used directly in NGLScene. This shift changed my code design by introducing many smaller functions and member variables. To avoid excessive function buildup, I used signal-gathering functions. For example, the getPBR() function in MainWindow.cpp collects all PBR parameters from the UI spin boxes and passes them to updatePBR(), which initializes the relevant PBR members in the NGLScene class for use in paintGL(). This approach avoids the need for a separate function for each individual parameter.

---
#### Final Oputput 

Please see the videos below to demonstrate my cloth simulation and UI.

[Screencast from 21-05-25 01:53:45.webm](https://github.com/user-attachments/assets/840366f0-7e12-46a2-b687-1eeee6b83226)

[Screencast from 21-05-25 01:55:44.webm](https://github.com/user-attachments/assets/282989d6-870b-4db7-94ed-c716cf0c1828)

[Screencast from 21-05-25 01:48:47.webm](https://github.com/user-attachments/assets/f3618d8a-7683-45e0-8cc7-082bf9e60893)

[Screencast from 21-05-25 05:35:22.webm](https://github.com/user-attachments/assets/02e56db0-f99b-4301-8fee-41b16cacb44c)

---
##### Reflection 

As my first C++, OpenGL and Qt project there are many aspects I am very happy with. Especially visually the real time implementation and toggling of wind direction, strength and hanging of the cloth. However, there are a few things id improve in my work flow and also in my outcome. The addition of Qt UI window to my code massively altered my workflow and also code design. Being able to see parameter value impact in real time sped up error handling. In the example above of discovering my cloth-cloth collisions was being limited by my small cloth thickness value, being able to add this button and see what value was suitable was very helpful. Therefore, in reflection I would set up my UI controls and slots a lot sooner in my to reduce code alterations and help with understanding parameter changes. Going forward, I would focus on structuring my code in a more organized way and applying closer to object-oriented principles like those in SOLID. This would help improve maintainability and make future changes easier to implement.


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
 










