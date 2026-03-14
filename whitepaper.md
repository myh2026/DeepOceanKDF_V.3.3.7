##  English 
# Deep Ocean KDF v3.3.7 Technical Whitepaper
## A Key Derivation Function Based on Integer-Domain Fractal Fitting and Chaotic Dynamics

## Abstract

With the rapid advancement of parallel computing hardware (GPUs, ASICs, FPGAs), traditional hash-iteration-based Key Derivation Functions (KDFs) face increasingly severe security challenges. This paper proposes a novel Key Derivation Function: Deep Ocean KDF v3.3.7. The algorithm abandons the traditional design paradigm based on algebraic group operations or table-lookup permutations and innovatively implements the theory of **Integer-Domain Fractal Fitting**. By superimposing controlled discrete triangular wave sequences, the algorithm constructs a chaotic mapping with "everywhere non-differentiable" properties within a finite state space. This paper elaborates on its core mathematical model—the **Dual-Element Coupled Fractal Summation**—and demonstrates that by introducing absolute value singularities and multiplicative expansion, the system's fixed points degenerate into repellers, thereby naturally possessing the capability to resist differential and linear cryptanalysis. Furthermore, the algorithm introduces a dynamic memory topology reorganization mechanism to effectively defend against time-memory trade-off attacks. Theoretical analysis and preliminary testing indicate that the algorithm possesses high security while exhibiting unique chaotic cryptography characteristics.

---

## Chapter 1: Introduction

### 1.1 Background

Key Derivation Functions are one of the cornerstones of modern cryptographic systems, widely used in scenarios such as password storage, key agreement protocols, and encryption key generation. For a long time, this field has been dominated by algorithms such as PBKDF2, bcrypt, and Argon2. However, with the exponential growth of computing power, especially the capabilities of specialized hardware to parallelize specific algorithms, traditional KDFs based on fixed iteration structures face immense defensive pressure.

Existing KDF design philosophies are mostly based on two assumptions: first, increasing time cost through computational iterations; second, increasing hardware manufacturing costs through memory dependencies. However, as long as the internal nonlinear transformation of the algorithm follows deterministic algebraic rules (such as AES's S-Box or SHA's modular addition operations), attackers can theoretically always construct simplified algebraic models for approximation.

### 1.2 Problem Statement

Traditional block cipher or hash function designs often pursue a balance between "confusion" and "diffusion" within a limited number of rounds. However, this design usually relies on smooth algebraic structures. For instance, standard table-lookup substitution provides non-linearity, but its differential distribution table remains deterministic. Is there a mathematical structure that can fundamentally preclude the possibility of "smooth approximation"?

### 1.3 Research Motivation

In exploring chaos theory and fractal geometry, we discovered a special class of functions—the Weierstrass function. Such functions are continuous everywhere in the real domain but differentiable nowhere. This "everywhere non-differentiable" property means that the function graph is filled with cusps and jagged edges at any scale; no tangent line can be found, and thus, no linear approximation can be made.

Inspired by this, this study attempts to introduce this mathematical concept into the integer domain. We abandoned the traditional oscillatory convergence construction method and instead adopted a method of **Discrete Triangular Wave Superposition**. By constructing algebraic singularities using the absolute value function and introducing nonlinear expansion through multiplication, we successfully constructed a high-dimensional chaotic system in integer space. This system not only possesses mathematical non-differentiability but also exhibits repeller-dominated dynamic characteristics, providing a new mathematical barrier against advanced cryptanalysis.

---

## Chapter 2: Mathematical Model and Theoretical Basis

### 2.1 Integer-Domain Fractal Fitting

The core idea of Deep Ocean KDF is "fitting chaos." Unlike traditional constructions based on group operations, we view the key derivation process as constructing a complex manifold in state space.

Let the input state be $x \in \mathbb{Z}_{2^{64}}$, and the external disturbance term be $h$ (formed by mixing round constants and keys). Our goal is to construct a function $F(x)$ such that its output exhibits high randomness and unpredictability.

We propose the core formula as follows:

$$ F(x, y, h) = \underbrace{(x \oplus h)}_{\text{Non-autonomous Disturbance}} + \sum_{n=0}^{N-1} g_n(x \oplus y) \cdot \underbrace{\left| \left( k_n(x \oplus y) \cdot (x \oplus b_n) \bmod 2l_n \right) - l_n \right|}_{\text{Triangular Wave Generation Term } T_n} $$

Here, $N=64$ is the number of superposition layers, and $y$ is the neighbor state (the **Dual-Element Coupling** term).

### 2.2 Triangular Wave Generation and Singularity Introduction

The traditional Weierstrass function constructs non-differentiability using the infinite oscillation of trigonometric functions. We adopted a method more suitable for computer operations: constructing fold points using the absolute value function.

For the $n$-th layer of superposition, we first fold the integer axis using modulo arithmetic $k_n \cdot x \bmod 2l_n$ to generate a sawtooth wave. Subsequently, by subtracting $l_n$ and taking the absolute value, we transform the sawtooth wave into a triangular wave $T_n$.

**Key Mathematical Property**: The absolute value function $|u|$ is non-differentiable at $u=0$. At this point, the left derivative is $-k$, and the right derivative is $+k$, forming a sharp "V"-shaped cusp. This cusp is algebraically a **singularity**; it severs the transmission of linear relationships.

By superimposing 64 layers of triangular waves with different periods and phases, we construct a dense network of cusps in the output space. Since the cusp position of each layer changes dynamically, the final formed manifold exhibits extremely fragmented characteristics in the local range; any minute change in input will cause the output to jump violently between different cusps.

### 2.3 Dual-Element Coupling Mechanism

The parameters $k_n, l_n, g_n$ (slope, half-wavelength, gain) in the formula are not fixed constants but depend on the XOR sum of the input state $x$ and its neighbor state $y$: $x \oplus y$.

This design introduces the concept of **Coupled Chaos** into the dynamic system.
1.  **Dynamic Manifold**: The geometric shape of the function (wavelength, amplitude) deforms in real-time with the flow of data. This means that attackers cannot establish a fixed "differential distribution table" because the table itself changes with the data.
2.  **Instant Diffusion**: A change in neighbor $y$ immediately alters the transformation rules of $x$. This mechanism of "pulling one hair and moving the whole body" greatly accelerates the confusion process, breaking the delay of diffusion accumulation required in multiple rounds of traditional algorithms.

### 2.4 Non-Autonomous Dynamical System

At the beginning of the formula, we introduce $(x \oplus h)$. Here, $h$ represents the externally injected entropy source (key, salt, round constants).

In the iterative mapping $x_{n+1} = f(x_n)$, if $f$ is fixed, the system is autonomous and prone to falling into periodic orbits. By introducing the time-varying parameter $h$, the system becomes a non-autonomous system. This means that the state transition trajectory depends not only on the current state but also on the current "time" or "environment." This effectively disrupts periodicity and prevents short-cycle traps in the state space.

---

## Chapter 3: Algorithm Architecture Design

The architecture of Deep Ocean KDF v3.3.7 is divided into four main layers, progressing layer by layer to build a defense-in-depth system.

### 3.1 Chaotic Core Layer

This is the heart of the algorithm, responsible for converting the mathematical model into computational logic.
*   **Fractal Summation**: Implements the mathematical formula described above. To adapt to computer integer arithmetic, the multiplication coefficient $k$ is forced to be odd and sufficiently large. This utilizes the multiplicative inverse property in modular arithmetic, ensuring the bijection and non-linearity of the mapping.
*   **Parameter Generation**: Uses a mix of bitwise operations and golden ratio constants to generate dynamic parameters. Version 3.3.7 introduces 64-bit multiplication diffusion, greatly enhancing the unpredictability of parameter generation.

### 3.2 Linear Diffusion Layer

Although the chaotic core provides strong non-linearity, a diffusion layer is needed to propagate local chaos to the global level.
*   **MDS Diffusion**: Drawing on the MixColumns design of the AES algorithm, it uses Maximum Distance Separable (MDS) matrices over the GF($2^8$) field to achieve optimal diffusion at the byte level.
*   **Bit Permutation**: Performs non-linear cyclic shifts on 64-bit state words to disrupt the statistical patterns of bit positions.

### 3.3 Memory Topology Layer

To counter GPU/ASIC attacks, the algorithm designs a memory-based defense mechanism.
*   **Tidal Filling**: In the initialization phase, a large block of memory is allocated according to the memory cost parameter, and state snapshots are filled into it.
*   **Dynamic Reordering**: One of the core features of v3.3.7. During computation, the algorithm not only reads and writes memory but also randomly swaps the positions of memory blocks. This "Forced Swap" operation destroys the locality principle of memory access, making it difficult for attackers to utilize Cache optimization or pre-fetching techniques, forcing the attacking device to possess full-bandwidth random access capabilities.

### 3.4 Output and Whitening Layer

In the output phase, the algorithm executes multiple rounds of "Whitecap Mixing" and whitening operations.
*   **Whitening**: Uses XOR operations between state words to eliminate potential statistical biases.
*   **Forced Cleaning**: Before extracting the output, final permutation rounds are executed to ensure all traces of intermediate states are thoroughly mixed.

---

## Chapter 4: Security Analysis

### 4.1 Resistance to Differential Cryptanalysis

The core of differential cryptanalysis lies in finding statistical patterns between input differences $\Delta X$ and output differences $\Delta Y$.

In Deep Ocean KDF, due to the **non-differentiability** of the core function, a minute change in input (such as a 1-bit flip) can easily cause the intermediate term $k \cdot x$ to cross the boundary of the modulo operation, thereby triggering the "cusp" of the absolute value function.
Once a cusp is triggered, the output value undergoes a violent jump rather than a linear change. Since 64 layers of such structures are superimposed, differential trajectories diverge rapidly during propagation, preventing the formation of effective characteristic paths. Attackers cannot establish a linear approximation model for input-output differences.

### 4.2 Dynamical System Properties: Repeller Dominance

In dynamical systems, fixed points are divided into attractors and repellers.
*   **Attractors**: Cause system state collapse, generating weak keys or short cycles, which are taboo in cryptographic algorithms.
*   **Repellers**: Cause system state divergence, generating avalanche effects.

Through qualitative analysis of the algorithm's Jacobian matrix (difference matrix in the discrete case), due to the core multiplication term $k > 1$, the folding effect of modulo arithmetic, and the reflection effect of absolute value, the modulus of the "derivative" near fixed points is usually greater than 1. This means that the vast majority of fixed points are **Repellers**. This guarantees the algorithm's natural **Avalanche Effect**: any state approaching a fixed point is rapidly pushed away, ensuring a high-entropy distribution of the output.

### 4.3 Resistance to Algebraic Attacks

Algebraic attacks attempt to model encryption algorithms as multivariate equation systems for solving. Deep Ocean KDF introduces two key countermeasures:
1.  **High-Degree Non-linearity**: Multiplication operations raise the algebraic degree to extremely high levels, causing the complexity of solving the equation system to grow exponentially.
2.  **Dynamic Parameters**: Since parameters $k, l$ depend on input $x$, the equation system becomes an indeterminate equation or a high-order recursive equation, making the solution space extremely sparse, rendering algebraic attacks computationally infeasible.

### 4.4 Memory Hardness

Both the time complexity and space complexity of the algorithm are adjustable. By introducing a random memory swap mechanism, the algorithm forcibly requires the total bandwidth for memory access to approach the theoretical maximum. This effectively defends against time-memory trade-off attacks, as attackers cannot trade time for space advantages or vice versa.

---

## Chapter 5: Engineering Implementation and Performance Evaluation

### 5.1 Constant-Time Implementation

The core arithmetic logic (integer addition, subtraction, multiplication, bitwise operations) of the code is naturally suitable for constant-time implementation, effectively defending against timing-based side-channel attacks. Although memory access is data-dependent, the addition of perturbation mechanisms masks the true access patterns, reducing the success rate of cache-based side-channel attacks.

### 5.2 Entropy Collection and Initialization

The algorithm integrates a ChaCha20 pseudo-random number generator and ensures high-quality initialization states through multi-source entropy collection using the `getrandom` system call, CPU timestamps (RDTSC), and stack addresses.

### 5.3 Performance Benchmarking

Under a standard x86_64 architecture, the algorithm exhibits expected performance characteristics.
*   **Throughput**: Throughput decreases linearly with the increase of memory cost $m\_cost$, consistent with the characteristics of memory-hard algorithms.
*   **Latency**: Computation time is directly proportional to the time cost $t\_cost$.
*   **Statistical Testing**: Output data passes NIST SP 800-22 partial statistical test suites and Chi-square tests, exhibiting good randomness properties.

---

## Chapter 6: Conclusion

Deep Ocean KDF v3.3.7 is a bold attempt to combine fractal geometry in theoretical mathematics with modern cryptographic engineering. We have demonstrated that by superimposing triangular waves in the integer domain and constructing absolute value singularities, it is possible to design a chaotic system with natural resistance to differential cryptanalysis.

The core value of this algorithm lies in its **original mathematical construction**:
1.  Utilizing the **non-differentiable points of the absolute value function** to construct a nonlinear barrier.
2.  Achieving dynamic manifolds and speed-of-light diffusion through **Dual-Element Coupling**.
3.  Designing a **repeller-dominated** dynamical system to ensure the avalanche effect.

This not only provides a new option for the field of key derivation functions but also offers a valuable engineering sample for the study of chaos cryptography. Nevertheless, as a newly proposed algorithm, it still requires broader and deeper third-party security audits and peer review to further verify its security in extreme environments.

In the future, we will continue to optimize its performance on embedded devices and mobile platforms and explore its application potential in zero-knowledge proofs and post-quantum cryptography.

---

## Appendix A: Key Formula Symbol Table

*   $x$: Current state vector (64-bit integer).
*   $y$: Neighbor state vector, used for Dual-Element Coupling.
*   $h$: External disturbance term (round constants, key mixing).
*   $k_n$: Slope parameter of the $n$-th wave layer, generated by $x \oplus y$.
*   $l_n$: Half-wavelength parameter of the $n$-th wave layer.
*   $g_n$: Gain coefficient of the $n$-th wave layer.
*   $T_n$: Triangular wave function generated by the $n$-th layer.
*   $N$: Total number of fractal superposition layers (64 in this version).

## Appendix B: References

*   Shannon, C. E. (1949). Communication Theory of Secrecy Systems.
*   Weierstrass, K. (1872). Über continuirliche Functionen eines reellen Arguments, die für keinen Werth des letzeren einen bestimmten Differentialquotienten besitzen.
*   Devaney, R. L. (1989). An Introduction to Chaotic Dynamical Systems.