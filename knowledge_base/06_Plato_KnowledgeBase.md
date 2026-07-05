# Paper Metadata

Title: Plato: Approximate Analytics over Compressed Time Series with Tight Deterministic Error Guarantees

Authors: Chunbin Lin, Etienne Boursier, Yannis Papakonstantinou

Year: 2019 (arXiv:1808.04876v2, Sep 2019)

Venue / Journal / Conference: arXiv preprint (published Sep 13, 2019)

DOI (if available): arXiv:1808.04876v2

Keywords: Approximate Analytics, Time Series Compression, Deterministic Error Guarantees, Amplitude Independence, Linear Scalable Family

---

# Problem Definition

论文解决什么问题？
- 在压缩时间序列上执行近似分析（如 correlation、cross-correlation）时，没有一个系统能为涉及多个独立压缩时间序列的复杂表达式提供紧致的确定性误差界（deterministic error guarantees）。已有方法只支持单时序的简单聚合。

输入是什么？
- 压缩存储的时间序列 $T_1, ..., T_n$（每个被分段并用估计函数族中的函数近似）；TSA（Time Series Analytic）表达式 $q$（含向量运算符 $+, -, \times, \text{Shift}$、算术运算符 $+, -, \times, \div, \sqrt{} $、聚合 Sum）

输出是什么？
- 近似答案 $\hat{R}$ + 确定性误差保证 $\hat{\varepsilon}$（确定性误差界范围 $[\hat{R} - \hat{\varepsilon}, \hat{R} + \hat{\varepsilon}]$）

目标优化什么指标？
- 误差保证的紧致性（tightness）——$\hat{\varepsilon}$ 尽可能接近真实误差 $\varepsilon$；运行时效率

约束条件是什么？
- 每个时间序列独立压缩（分段可能不对齐）；压缩函数族由用户选择；估计函数最小化欧氏距离

论文假设了哪些前提？
- 时间离散且所有时间序列分辨率相同；全局时间域为 $[1, n]$；估计函数最小化 reconstruction error（Euclidean distance）；时间序列值在分段内连续且存在依赖

---

# Core Idea

为每个压缩段预计算 1-3 个误差度量（$\|\varepsilon_T\|_2$, $\|f_T\|_2$, $\gamma_T$），在查询时通过误差度量传播和段组合选择计算出涉及多个独立压缩时间序列的任意 TSA 表达式的紧致确定性误差界；识别出 Vector Space (VS) 和 Linear Scalable Family (LSF) 两类函数族能产生 Amplitude Independence (AI) 的高质量误差界。

---

# Data Structure

## DS1: Compressed Segment Representation $\tilde{T}_i$

Name: $\tilde{T}_i = (a, b, \tilde{f}^*_T, \Phi(T))$

Purpose: 单个时间序列段的压缩表示

Stored Fields:
- $a$：起始时间位置
- $b$：结束时间位置
- $\tilde{f}^*_T$：估计函数的物理表示（系数 + 函数族标识符 $\tau$）
- $\Phi(T) = \{\|\varepsilon_T\|_2, \|f_T\|_2, \gamma_T\}$：误差度量集（1-3 个，取决于函数族）

Relationships with Other Structures: 时间序列 $T$ 存储为 $L_T = (\tilde{T}_1, ..., \tilde{T}_k)$

Update Mechanism: 插入时一次性计算

Memory Characteristics:
- $\tilde{f}^*_T$：$\dim(F)$ 个系数（如 1-degree polynomial: 2 coefficients; Gaussian: 4 coefficients）
- $\Phi(T)$：VS 中可省略 $\gamma_T$（恒为 0）；LSF 中可省略 $\|f_T\|_2$

## DS2: Error Measures $\Phi(T)$

Name: $\Phi(T) = \{\|\varepsilon_T\|_2, \|f_T\|_2, \gamma_T\}$

Purpose: 查询时传播计算误差保证所需的关键中间量

Stored Fields:
- $\|\varepsilon_T\|_2 = \sqrt{\sum_{i=a}^{b}(T[i] - f^*_T(i))^2}$：L2-norm of estimation errors
- $\|f_T\|_2 = \sqrt{\sum_{i=a}^{b}(f^*_T(i))^2}$：L2-norm of estimated values
- $\gamma_T = |\sum_{i=a}^{b} T[i] - \sum_{i=a}^{b} f^*_T(i)|$：Absolute reconstruction error

Relationships with Other Structures: 每 segment 存储一份

Update Mechanism: 压缩时预计算

Memory Characteristics: 3 个标量 per segment（VS 中 $\gamma_T = 0$ 可省；LSF 中 $\|f_T\|_2$ 可省）

## DS3: Segment List $L_T$

Name: $L_T = (\tilde{T}_1, ..., \tilde{T}_k)$

Purpose: 一个完整时间序列的压缩表示，由 $k$ 个 segment 组成

Stored Fields: $(a, b, \tilde{f}^*_T, \Phi(T))$ 序列

Relationships with Other Structures: 与 function family identifier $\tau$ 关联

Update Mechanism: 分段算法（Fixed-Length FL 或 Sliding Window SW）决定

Memory Characteristics: $k$ 个 segment × (系数数 + 误差度量数)

## DS4: Error Distribution Array $E_T$

Name: $E_{T_1}, E_{T_2}$

Purpose: OS（Optimal Segment Combination）算法中的中间数据结构

Stored Fields:
- $E_{T_1} = \{\|\varepsilon_{T_i^1}\|_2 \times (\sum_{j \in \Pi_{T_2, [a_i^1, b_i^1]}} \|\varepsilon_{T_j^2}\|_2^2)^{1/2} \mid 1 \leq i \leq k_1\}$
- $E_{T_2} = \{\|\varepsilon_{T_i^2}\|_2 \times (\sum_{j \in \Pi_{T_1, [a_i^2, b_i^2]}} \|\varepsilon_{T_j^1}\|_2^2)^{1/2} \mid 1 \leq i \leq k_2\}$

Relationships with Other Structures: OS algorithm 输入

Update Mechanism: 查询时计算

Memory Characteristics: $O(k_1 + k_2)$

---

# Compression Algorithm

Algorithm Name: Segment-based compression with estimation function minimization

Input: Time series $T$，segmentation algorithm identifier，function family $\mathcal{F}$

Output: $L_T = (\tilde{T}_1, ..., \tilde{T}_k)$

Compression Type: Piecewise Approximation（多种函数族可选：多项式、高斯、三角函数等）

Workflow:
1. 使用选定的分段算法（Fixed-Length FL 或 Sliding Window SW）将 $T$ 划分为 $k$ 个段
2. 对每段 $T_i$，选择最佳估计函数 $f^*_{T_i} = \arg\min_{f \in \mathcal{F}} (\sum_{j=a}^{b} (T[j] - f(j))^2)^{1/2}$
3. 计算 $\Phi(T_i) = \{\|\varepsilon_{T_i}\|_2, \|f_{T_i}\|_2, \gamma_{T_i}\}$
4. 存储 $\tilde{T}_i = (a, b, \tilde{f}^*_{T_i}, \Phi(T_i))$

Time Complexity: 取决于分段算法和函数族（论文主要关注查询时的误差保证计算）

Space Complexity: $O(k \cdot \dim(\mathcal{F}))$

---

# Algorithm Variants

## Variant 1: Fixed-Length Segmentation (FL)
- Difference from Main Algorithm: 等长分段
- Advantages: Segment aligned（简化误差保证计算）
- Disadvantages: 压缩质量较低，误差较大
- Applicable Scenario: 不需要最优压缩的简单场景

## Variant 2: Sliding Window Segmentation (SW)
- Difference from Main Algorithm: 变长分段
- Advantages: 更好压缩率，更小误差
- Disadvantages: Segment misaligned（误差保证计算更复杂）
- Applicable Scenario: 需要高质量压缩和紧致误差保证的实际场景

---

# Time-Series Specific Features

Error Bound Type: Deterministic error guarantee（100% certainty，论文明确与 probabilistic error guarantee 区分）

Error Bound Formula: $\hat{\varepsilon} \geq |\hat{R} - R|$（对 TSA 表达式计算的上界）

Streaming Support: Not Supported

Streaming Mechanism: Not mentioned in paper

Window Size: SW 算法动态决定

Batch Size: Not applicable

Segment Granularity: Both Fixed and Adaptive (FL + SW)

Lossless or Lossy: Lossy（但提供 deterministic error guarantees）

Out-of-Order Data Support: Not mentioned in paper

Online Update Support: Not Supported（压缩在插入时完成）

Concept Drift Handling: Not mentioned in paper

Missing Value Handling: Not mentioned in paper

---

# Query Algorithm

## Query 1: Error Guarantee for Any TSA Expression

Algorithm Name: Error guarantee computation for TSA

Input: TSA expression $q$，compressed segments $L_{T_1}, ..., L_{T_n}$

Output: $\hat{R}$（近似答案）+ $\hat{\varepsilon}$（确定性误差保证）

Workflow:
1. 将 TSA 分解为 $q = Agg_1 \otimes Agg_2 \otimes ... \otimes Agg_n$
2. 对每个 $Agg_i = \text{Sum}(T)$：
   a. 若 $T$ 是输入时间序列：$\hat{\varepsilon}_{Agg} = \sum_{i=1}^{k} \gamma_{T_i}$
   b. 若 $T$ 是派生时间序列（通过 Constant/Shift/+/-/×）：通过误差度量传播从底向上计算 $\Phi(T)$，$\hat{\varepsilon}_{Agg} = \gamma_T$
3. 组合各 $Agg_i$ 的误差界得到最终 $\hat{\varepsilon}$

Time Complexity: 取决于段数和 TSA 表达式复杂度

Space Complexity: Error measures propagation

## Query 2: Optimal Segment Combination (OS) — Algorithm 1

Algorithm Name: OS (Optimal Segment Combination)

Purpose: 在 misaligned segments 场景下计算最小的 $|\langle \varepsilon_{T_1}, \varepsilon_{T_2} \rangle|$

Input: $L_{T_1}, L_{T_2}$

Output: Segment combination $OPT(L_{T_1}, L_{T_2})$

Workflow: 计算 $E_{T_1}, E_{T_2}$ → 交替累加 $\varepsilon_1, \varepsilon_2$ → 每次 $\varepsilon$ 较小时记录当前 domain 为组合段

Time Complexity: $O(k_1 + k_2)$

Space Complexity: $O(k_1 + k_2)$

---

# Query Capability Matrix

Point Query: Not Explicitly Supported（压缩表示隐含可计算 f(k)，但论文未将其作为查询能力讨论）

Range Query: Supported as range aggregation（Sum(T,a′,b′) per Table 3 grammar）

Aggregation Query: Supported（Sum, Average, Variance, Standard Deviation — 见 Table 4）

Similarity Search: Not mentioned in paper

Whole Sequence Matching: Not Explicitly Supported（Correlation/cross-correlation 作为 TSA expression 支持，但非通用序列匹配语义）

Subsequence Matching: Not Explicitly Supported（Sum(T,a′,b′) 是 range aggregation，而非 subsequence matching）

kNN Query: Not mentioned in paper

Top-k Query: Not Explicitly Supported at Plato level（Example 1 中的 top-10 由 SQL ORDER BY 实现，非 Plato 误差保证机制的核心能力）

Online Query: Supported（precomputed error measures enable fast guarantees）

Streaming Query: Not Discussed

---

# Index Structure

Not mentioned in paper（Plato 不是索引结构，而是压缩表示上的误差保证框架）

---

# Mathematical Formulas

## Formula 1: Estimation Function Selection (Equation 1)

LaTeX:
$$f^*_T = \arg\min_{f \in \mathcal{F}} \left(\sum_{i=a}^{b} (T[i] - f(i))^2\right)^{1/2}$$

Meaning: 从函数族 $\mathcal{F}$ 中选择使欧氏距离（L2 重构误差）最小的函数

Variables:
- $T = (T[a], ..., T[b])$：时间序列段
- $\mathcal{F}$：用户选择的压缩函数族
- $f^*_T$：最优估计函数

Where Used: Section 3.1

## Formula 2: Error Measure $\|\varepsilon_T\|_2$

LaTeX:
$$\|\varepsilon_T\|_2 = \sqrt{\sum_{i=a}^{b} (T[i] - f^*_T(i))^2}$$

Meaning: 估计误差的 L2-norm

Variables:
- $\varepsilon_T = T - f^*_T$：误差向量
- $[a, b]$：段的时间域

Where Used: Section 3.2, Table 2

## Formula 3: Error Measure $\|f_T\|_2$

LaTeX:
$$\|f_T\|_2 = \sqrt{\sum_{i=a}^{b} (f^*_T(i))^2}$$

Meaning: 估计值的 L2-norm（反映信号振幅）

Where Used: Section 3.2, Table 2

## Formula 4: Error Measure $\gamma_T$

LaTeX:
$$\gamma_T = \left|\sum_{i=a}^{b} T[i] - \sum_{i=a}^{b} f^*_T(i)\right|$$

Meaning: 绝对重构误差（总和的差值的绝对值）

Where Used: Section 3.2, Table 2

## Formula 5: Error Guarantee for Sum(T1×T2) on Aligned Segments — ANY (Formula 2)

LaTeX:
$$\varepsilon \leq \sum_{i=1}^{k} \left( \|\varepsilon_{T_i^1}\|_2 \|\varepsilon_{T_i^2}\|_2 + \|\varepsilon_{T_i^1}\|_2 \|f_{T_i^2}\|_2 + \|f_{T_i^1}\|_2 \|\varepsilon_{T_i^2}\|_2 \right)$$

Meaning: 对齐分段（ANY 函数族）下 Sum(T1×T2) 的误差保证——三项分别对应误差-误差、误差-估计、估计-误差的交互

Variables:
- $T_i^1, T_i^2$：对齐的第 $i$ 个段（同 domain $[a_i, b_i]$）
- $k$：段数

Where Used: Section 4.1, Formula 2

## Formula 6: Error Guarantee for Sum(T1×T2) on Aligned Segments — VS (Formula 3)

LaTeX:
$$\varepsilon = \left|\sum_{i=1}^{k} \left( \underbrace{\langle \varepsilon_{T_i^1}, f^*_{T_i^2} \rangle}_{=0 \text{ in VS}} + \underbrace{\langle \varepsilon_{T_i^2}, f^*_{T_i^1} \rangle}_{=0 \text{ in VS}} + \langle \varepsilon_{T_i^1}, \varepsilon_{T_i^2} \rangle \right)\right| \leq \sum_{i=1}^{k} \left( \|\varepsilon_{T_i^1}\|_2 \|\varepsilon_{T_i^2}\|_2 \right)$$

Meaning: VS 函数族下的 AI（Amplitude Independent）误差保证——仅依赖重构误差的 L2-norm，不依赖信号振幅 $\|f_T\|_2$

Variables:
- $\langle f_1, f_2 \rangle = \sum_{i=a}^{b} f_1(i) f_2(i)$：内积
- VS 内积的前两项为 0（正交投影性质）

Where Used: Section 4.1.1, Formula 3

## Formula 7: Error Guarantee for Sum(T1×T2) on Misaligned Segments — ANY (Formula 4, simplified)

LaTeX:
$$\varepsilon \leq \underbrace{\sum_{i=1}^{k_1} \left( \|\varepsilon_{T_i^1}\|_2 \times \Big(\sum_{j \in \Pi_{T_2, [a_i^1, b_i^1]}} \|f_{T_j^2}\|_2^2\Big)^{1/2} \right) + \sum_{i=1}^{k_2} \left( \|\varepsilon_{T_i^2}\|_2 \times \Big(\sum_{j \in \Pi_{T_1, [a_i^2, b_i^2]}} \|f_{T_j^1}\|_2^2\Big)^{1/2} \right)}_{\text{Formula 4 }\textcircled{1}} + \underbrace{|\langle \varepsilon_{T_1}, \varepsilon_{T_2} \rangle|}_{\text{Formula 4 }\textcircled{2}}$$

Meaning: 不对齐分段（ANY）下 Sum(T1×T2) 的误差保证

Variables:
- $\Pi_{T, [a, b]}$：时间序列 $T$ 中覆盖 domain $[a, b]$ 的段集合
- $k_1, k_2$：$T_1, T_2$ 的段数

Where Used: Section 4.2, Formula 4

## Formula 8: $|\langle \varepsilon_{T_1}, \varepsilon_{T_2} \rangle|$ via IS Strategy (Independent Segments)

LaTeX:
$$|\langle \varepsilon_{T_1}, \varepsilon_{T_2} \rangle| \leq \sum_{i=1}^{k_1} \left|\langle \varepsilon_{T_1|_{[a_i^1, b_i^1]}}, \varepsilon_{T_2|_{[a_i^1, b_i^1]}} \rangle\right| = \sum_{i=1}^{k_1} \left|\langle \varepsilon_{T_i^1}, \varepsilon_{T_2|_{[a_i^1, b_i^1]}} \rangle\right| \leq \sum_{i=1}^{k_1} \left( \|\varepsilon_{T_i^1}\|_2 \Big(\sum_{j \in \Pi_{T_2, [a_i^1, b_i^1]}} \|\varepsilon_{T_j^2}\|_2^2\Big)^{1/2} \right)$$

Meaning: IS 策略——按 $T_1$ 的段域独立计算，使用所有覆盖段

Where Used: Section 4.2.1

## Formula 9: $|\langle \varepsilon_{T_1}, \varepsilon_{T_2} \rangle|$ via OS Strategy (Optimal Segments)

LaTeX:
$$|\langle \varepsilon_{T_1}, \varepsilon_{T_2} \rangle| \leq \sum_{[a,b] \in OPT(L_{T_1}, L_{T_2})} \left|\langle \varepsilon_{T_1|_{[a,b]}}, \varepsilon_{T_2|_{[a,b]}} \rangle\right| \leq \sum_{[a,b] \in OPT(L_{T_1}, L_{T_2})} \left( \Big(\sum_{i \in \Pi_{T_1, [a,b]}} \|\varepsilon_{T_i^1}\|_2^2\Big)^{1/2} \Big(\sum_{i \in \Pi_{T_2, [a,b]}} \|\varepsilon_{T_i^2}\|_2^2\Big)^{1/2} \right)$$

Meaning: OS 策略——找到使 $|\langle \varepsilon_{T_1}, \varepsilon_{T_2} \rangle|$ 最小的最优段组合

Variables:
- $OPT(L_{T_1}, L_{T_2})$：OS 算法返回的最优段组合

Where Used: Section 4.2.1

## Formula 10: Error Distribution Array $E_{T_1}$

LaTeX:
$$E_{T_1} = \left\{ \|\varepsilon_{T_i^1}\|_2 \times \Big(\sum_{j \in \Pi_{T_2, [a_i^1, b_i^1]}} \|\varepsilon_{T_j^2}\|_2^2\Big)^{1/2} \;\middle|\; 1 \leq i \leq k_1 \right\}$$

Meaning: OS 算法中的误差分布数组

Where Used: Section 4.2.1

## Formula 11: Error Distribution Array $E_{T_2}$

LaTeX:
$$E_{T_2} = \left\{ \|\varepsilon_{T_i^2}\|_2 \times \Big(\sum_{j \in \Pi_{T_1, [a_i^2, b_i^2]}} \|\varepsilon_{T_j^1}\|_2^2\Big)^{1/2} \;\middle|\; 1 \leq i \leq k_2 \right\}$$

Where Used: Section 4.2.1

## Formula 12: Misaligned $1\textcircled{1}$ with LSF Orthogonal Optimization (Formula 5)

LaTeX:
$$\sum_{i=1}^{k_1} \left( \|\varepsilon_{T_i^1}\|_2 \times \underbrace{\|f_{T_2|_{[a_i^1, b_i^1]}} - f^*_{T_i^1}\|_2}_{=0 \text{ if aligned}} \right) + \sum_{i=1}^{k_2} \left( \|\varepsilon_{T_i^2}\|_2 \times \underbrace{\|f_{T_1|_{[a_i^2, b_i^2]}} - f^*_{T_i^2}\|_2}_{=0 \text{ if aligned}} \right)$$

Meaning: LSF 函数族下，不对齐分段的 Formula 4 $1\textcircled{1}$ 被优化——$\|f_{T_2|_{[a_i^1, b_i^1]}} - f^*_{T_i^1}\|_2$ 替代了 $\|f_{T_2|_{[a_i^1, b_i^1]}}\|_2$（对齐时差值为 0）

Variables:
- $f_{T_1}$：$T_1$ 的所有段估计函数的拼接
- $f_{T_1|_{[a_i^2, b_i^2]}}$：$f_{T_1}$ 限制到 $[a_i^2, b_i^2]$

Where Used: Section 4.2.2, Formula 5

## Formula 13: Complete Error Guarantee Table Formulations (Table 1)

**Sum(T1×T2), Aligned, ANY:**
$$\hat{\varepsilon} = \sum_{i=1}^{k} \left( \|\varepsilon_{T_i^1}\|_2 \|\varepsilon_{T_i^2}\|_2 + \|\varepsilon_{T_i^1}\|_2 \|f_{T_i^2}\|_2 + \|f_{T_i^1}\|_2 \|\varepsilon_{T_i^2}\|_2 \right) \quad \text{(AI: ✗, per Formula 2)}$$

**Sum(T1×T2), Aligned, VS (包含 LSF，对齐时退化为同一公式):**
$$\hat{\varepsilon} = \sum_{i=1}^{k} \left( \|\varepsilon_{T_i^1}\|_2 \|\varepsilon_{T_i^2}\|_2 \right) \quad \text{(AI: ✓, Lemma 1 正交投影消除 ε×f 和 f×ε 项, per Formula 3)}$$

**Sum(T1×T2), Misaligned, LSF (见 Formula 5):**
$$\hat{\varepsilon} = \sum_{i=1}^{k_1} \left( \|\varepsilon_{T_i^1}\|_2 \times \|f_{T_2|_{[a_i^1, b_i^1]}} - f^*_{T_i^1}\|_2 \right) + \sum_{i=1}^{k_2} \left( \|\varepsilon_{T_i^2}\|_2 \times \|f_{T_1|_{[a_i^2, b_i^2]}} - f^*_{T_i^2}\|_2 \right) + \sum_{[a,b] \in OPT(L_{T_1}, L_{T_2})} \left( \Big(\sum_{i \in \Pi_{T_1, [a,b]}} \|\varepsilon_{T_i^1}\|_2^2\Big)^{1/2} \times \Big(\sum_{i \in \Pi_{T_2, [a,b]}} \|\varepsilon_{T_i^2}\|_2^2\Big)^{1/2} \right) \quad \text{(AI: ✓, LSF 性质保证)}$$

**Sum(T1+T2), ANY (Aligned & Misaligned):**
$$\hat{\varepsilon} = \sum_{i=1}^{k} (\gamma_{T_i^1} + \gamma_{T_i^2}) \quad \text{(AI: ✓)}$$

**Sum(T1-T2), ANY (Aligned & Misaligned):**
$$\hat{\varepsilon} = \sum_{i=1}^{k} (\gamma_{T_i^1} + \gamma_{T_i^2}) \quad \text{(AI: ✓)}$$

## Formula 14: Lemma 1 — Orthogonal Projection Property

LaTeX: Let $\mathcal{F}$ be a function family that forms a Vector Space (VS) and $f^*_T \in \mathcal{F}$ be the estimation function of time series $T$. Then $f^*_T$ is the orthogonal projection of $T$ onto $\mathcal{F}$.

Meaning: $\langle \varepsilon_T, f_T \rangle = 0$ for any $f_T \in \mathcal{F}$（误差向量与函数族中的所有函数正交）

Consequences:
- $\langle \varepsilon_{T_i^1}, f^*_{T_i^2} \rangle = 0$ and $\langle \varepsilon_{T_i^2}, f^*_{T_i^1} \rangle = 0$
- $\gamma_T = 0$（因为 $\gamma_T = \langle T - f^*_T, \mathbf{1} \rangle = 0$，常数函数 $\mathbf{1}$ 在 VS 中）

Where Used: Section 4.1.1, Lemma 1

## Formula 15: Definition 1 — Linear Scalable Family (LSF)

LaTeX: Let $\mathcal{F}$ be a function family defined in domain $[a, b]$. $\mathcal{F}$ is a linear scalable family if for any function $f \in \mathcal{F}$ and any range $[a', b'] \subseteq [a, b]$, there exists a function $f' \in \mathcal{F}$ such that $\text{Shift}(f|_{[a', b']}, a - a') = f'|_{[a, a+b'-a']}$.

Meaning: LSF 函数族中，任意函数在任意子域上的限制都可以通过平移映射回同一函数族中的函数

Where Used: Section 4.2.2, Definition 1

## Formula 16: Lemma 2 — Polynomial Family is LSF

LaTeX: The polynomial family belongs to the linear scalable family.

Where Used: Section 4.2.2, Lemma 2

## Formula 17: Efficient Computation via Orthonormal Basis

LaTeX: The distance between two estimation functions can be efficiently computed using $\dim(\mathcal{F})$ coefficients in the orthonormal basis, and the coefficients of a restriction can be computed in $O(\dim(\mathcal{F})^3)$.

Where Used: Section 4.2.2

## Formula 18: TSA Expressions for Common Statistics (Table 4)

**Average $\mu_{T_1}$:**
$$\mu_{T_1} = \frac{1}{b_1 - a_1 + 1} \left( \sum_{i=a_1}^{b_1} T_1[i] \right) = \frac{1}{b_1 - a_1 + 1} (\text{Sum}(T_1))$$

**Standard Deviation $\sigma_{T_1}$:**
$$\sigma_{T_1} = \sqrt{\frac{1}{b_1 - a_1 + 1} \left( \sum_{i=a_1}^{b_1} (T_1[i] - \mu_{T_1})^2 \right)} = \sqrt{\frac{1}{b_1 - a_1 + 1} \times \text{Sum}(T_1 - \text{Constant}(\mu_{T_1}))}$$

**Correlation $r(T_1, T_2)$:**
$$r(T_1, T_2) = \frac{\sum_{i=\max(a_1, a_2)}^{\min(b_1, b_2)} \left( (T_1[i] - \mu_{T_1})(T_2[i] - \mu_{T_2}) \right)}{\sigma_{T_1} \times \sigma_{T_2}} = \frac{\text{Sum}\left( (T_1 - \text{Constant}(\mu_{T_1})) \times (T_2 - \text{Constant}(\mu_{T_2})) \right)}{\sigma_{T_1} \times \sigma_{T_2}}$$

**Cross-correlation $r(T_1, T_2, m)$:**
$$r(T_1, T_2, m) = \frac{\sum_{i=\max(a_1, a_2+m)}^{\min(b_1, b_2+m)} \left( (T_1[i] - \mu_{T_1})(T_2[i+m] - \mu_{T_2}) \right)}{\sigma_{T_1} \times \sigma_{T_2}} = \frac{\text{Sum}\left( (T_1 - \text{Constant}(\mu_{T_1})) \times (\text{Shift}(T_2, m) - \text{Constant}(\mu_{T_2})) \right)}{\sigma_{T_1} \times \sigma_{T_2}}$$

**Auto-correlation $r(T_1, m)$:**
$$r(T_1, m) = \frac{\sum_{i=a_1+m}^{b_1} \left( (T_1[i] - \mu_{T_1})(T_1[i+m] - \mu_{T_1}) \right)}{\sigma_{T_1}^2} = \frac{\text{Sum}\left( (T_1 - \text{Constant}(\mu_{T_1})) \times (\text{Shift}(T_1, m) - \text{Constant}(\mu_{T_1})) \right)}{\sigma_{T_1} \times \sigma_{T_1}}$$

Where Used: Section 5, Table 4

## Formula 19: Inner Product Definition

LaTeX:
$$\langle f_1, f_2 \rangle = \sum_{i=a}^{b} f_1(i) f_2(i)$$

Meaning: 两个函数（向量）的内积

Where Used: Section 4.1

## Formula 20: Error Vector Definition

LaTeX:
$$\varepsilon_T = T - f^*_T = (T[a] - f^*_T(a), ..., T[b] - f^*_T(b))$$

Meaning: 原始值与估计值之差的向量

Where Used: Section 4.1

## Formula 21: Aggregation Error Guarantee (Base Time Series)

LaTeX: For input time series $T$, $\hat{\varepsilon}_{Agg} = \sum_{i=1}^{k} \gamma_{T_i}$

Meaning: 输入时间序列 Sum 聚合的误差保证 = 所有段 $\gamma_T$ 之和

Where Used: Section 4

---

# Pseudocode

**Memory State 定义：** 算法执行过程中需要长期保持的持久化状态变量（如缓冲区、哈希表、游标等）。

**统一状态空间（六篇论文通用）：IDLE / READY / BUILDING / BUFFERING / PROCESSING / UPDATING / DONE / ERROR**

## Algorithm 1: Optimal Segment Combination (OS)

Purpose: 在 misaligned segments 场景下计算最优段组合，使 $|\langle \varepsilon_{T_1}, \varepsilon_{T_2} \rangle|$ 最小化

Input: $L_{T_1}, L_{T_2}$

Output: $OPT(L_{T_1}, L_{T_2})$

Memory State:
| 持久化状态变量 | 类型 | 状态 |
|---|---|---|
| $\varepsilon_1, \varepsilon_2$：累积误差 | real | PROCESSING |
| $i_1, i_2$：当前段索引 | int | PROCESSING |
| $start$：当前 domain 起点 | int | PROCESSING |
| $OPT$：最优段组合列表 | List[(int, int)] | PROCESSING → DONE |
| $E_{T_1}, E_{T_2}$：误差分布数组 | real[] | PROCESSING |

Procedure:
```
eps1 := 0, eps2 := 0, i1 := 0, i2 := 0, start := 0
OPT := empty, current := empty
Compute E_{T1} and E_{T2}
while i1 < k1 or i2 < k2 do
    if b^1_{i1} <= b^2_{i2} then
        eps1 += E_{T1}[i1++]
    else
        eps2 += E_{T2}[i2++]
    if eps1 <= eps2 AND b^1_{i1} >= b^2_{i2} then
        current := [start, b^1_{i1}]
        OPT := OPT + {current}
        start := b^1_{i1} + 1
        eps2 := eps1
    if eps2 <= eps1 AND b^2_{i2} >= b^1_{i1} then
        current := [start, b^2_{i2}]
        OPT := OPT + {current}
        start := b^2_{i2} + 1
        eps1 := eps2
return OPT
```

Time Complexity: $O(k_1 + k_2)$

Space Complexity: $O(k_1 + k_2)$

---

# Experimental Setup

Hardware:
- CPU: Intel i7-4770 processor @ 3.6GHz
- Memory: 16 GB RAM
- Disk: Not mentioned in paper
- GPU: Not mentioned in paper
- Network: Not mentioned in paper

Software:
- Operating System: Ubuntu 14.04.1
- Compiler: g++ 4.8.4
- Programming Language: C++
- Library: Not mentioned in paper

Parameters:

| 参数名称 | 默认值 | 参数含义 |
|---|---|---|
| Segmentation algorithms | FL (Fixed-Length), SW (Sliding Window) | 分段方式 |
| Estimation function families | Polynomial (1-degree), Gaussian | 压缩函数族 |
| Compression ratio range | 100 to 10,000 | 实验评估范围 |
| Polynomial coefficients | 2 (a, b) | $\{ax + b \mid a,b \in \mathbb{R}\}$ |
| Gaussian coefficients | 4 (a, b, c, d) | $\{a \exp(-\frac{(x-b)^2}{2c^2}) + d\}$ |
| Polynomial error measures stored | 1 (VS group: $\gamma_T=0$ omitted; LSF: $\|f_T\|_2$ omitted) | 根据函数族决定 |
| Gaussian error measures stored | 3 (ANY group) | 全部存储 |

Parameter Tuning Range: Compression ratio 通过控制 error threshold 在 100–10,000 变化

Random Seed: Global seed (mentioned for sampling comparison only)

Run Count: All correlations in each dataset（平均报告含标准差）

Warm-up Count: Not mentioned in paper

Evaluation Protocol:
- 计算所有时间序列对之间的 correlation TSA
- 比较对齐（FL）与不对齐（SW）场景
- 与 sampling 方法对比（相同误差保证下的空间和时间）

---

# Dataset Characteristics

## Dataset 1: HF (Historical Forex Data)
- Dataset Name: Historical Forex Data (HF)
- Source: Real
- Real or Synthetic: Real
- Number of Records: 126,059,817 data points
- Time Span: Not mentioned in paper
- Sampling Rate: 1 millisecond resolution
- Dimensions: 15 time series
- Data Type: Real-valued
- Missing Values: Not mentioned in paper
- Noise Characteristics: Not mentioned in paper
- Train/Test Split: Not applicable
- Download Information Mentioned in Paper: Not mentioned in paper

## Dataset 2: HI (Historical IoT Data)
- Dataset Name: Historical IoT Data (HI)
- Source: Real
- Real or Synthetic: Real
- Number of Records: 2,676,311 data points
- Time Span: Not mentioned in paper
- Sampling Rate: 1 second resolution
- Dimensions: 14 time series
- Data Type: Real-valued
- Missing Values: Not mentioned in paper
- Noise Characteristics: Not mentioned in paper
- Train/Test Split: Not applicable
- Download Information Mentioned in Paper: Not mentioned in paper

## Dataset 3: HB (Historical Bitcoin Exchanges Data)
- Dataset Name: Historical Bitcoin Exchanges Data (HB)
- Source: Real
- Real or Synthetic: Real
- Number of Records: 1,669,835 data points
- Time Span: Not mentioned in paper
- Sampling Rate: 1 minute resolution
- Dimensions: 16 time series
- Data Type: Real-valued
- Missing Values: Not mentioned in paper
- Noise Characteristics: More random movements (更适合 Gaussian 建模)
- Train/Test Split: Not applicable
- Download Information Mentioned in Paper: Not mentioned in paper

## Dataset 4: HA (Historical Air Quality Data)
- Dataset Name: Historical Air Quality Data (HA)
- Source: Real
- Real or Synthetic: Real
- Number of Records: 1,587,258 data points
- Time Span: Not mentioned in paper
- Sampling Rate: 1 minute resolution
- Dimensions: 11 time series
- Data Type: Real-valued
- Missing Values: Not mentioned in paper
- Noise Characteristics: Not mentioned in paper
- Train/Test Split: Not applicable
- Download Information Mentioned in Paper: Not mentioned in paper

---

# Parameter Sensitivity

Most Sensitive Parameter: Compression ratio / Function family group (ANY vs VS vs LSF)

Reason: 误差保证的质量高度依赖于 (1) 压缩率（越高→误差越大）；(2) 函数族属于哪个 group（LSF > VS > ANY 在保证质量上）

Sensitivity Experiment: Yes

Key Observation:
- 压缩比 100 vs 10,000：真实误差和保证相差 13-16x
- Polynomial (LSF) 的误差保证比 Gaussian (ANY) 小 10x-160x
- AI 误差保证非常紧致：Error-Guarantee(SW) 仅比 True-Error(SW) 大 1.08x-1.11x
- OS 策略比 IS 策略的保证小约 5x
- 变长分段 (SW) 的误差保证比等长 (FL) 小 10x-20x

---

# Evaluation Metrics

## Metric 1: True Error
- Formula: $\varepsilon = |\hat{R} - R|$
- Meaning: 近似答案与精确答案的绝对差
- Optimization Goal: Minimize

## Metric 2: Error Guarantee
- Formula: $\hat{\varepsilon}$ (see Formulas above)
- Meaning: 确定性上界（100% confidence），$\hat{\varepsilon} \geq \varepsilon$ 永远成立
- Optimization Goal: Minimize（越接近 $\varepsilon$ 越好 = 越 tight）

## Metric 3: Runtime
- Formula: 执行所有 correlation TSAs 的总时间
- Meaning: 查询处理效率
- Optimization Goal: Minimize

## Metric 4: Space Cost
- Formula: Compressed data size / Original data size
- Meaning: 压缩后的存储开销
- Optimization Goal: Minimize

---

# Baselines

## Baseline 1: Original (Raw Data)
- Name: Original
- Core Idea: 在原始未压缩数据上的精确计算
- Why Chosen: 精确答案的参考 + 运行时上界

## Baseline 2: Sampling (Uniform Random)
- Name: Sampling with Chernoff bounds
- Core Idea: 随机采样 + 概率误差界（Chernoff bounds 用于确定样本量）
- Why Chosen: 与确定性保证对比（90%/95%/99% confidence vs Plato 100%）

## Baseline 3: Plato-FL (Fixed-Length)
- Name: Plato-FL
- Core Idea: Plato with fixed-length segmentation，误差保证计算使用 aligned formula
- Why Chosen: 对照 aligned vs misaligned

## Baseline 4: Plato-SW (Sliding Window)
- Name: Plato-SW
- Core Idea: Plato with variable-length segmentation，误差保证计算使用 misaligned formula + OS
- Why Chosen: 最实用的变体

---

# Innovation Extraction

Existing Limitation:
现有近似查询处理方法：(1) 概率方法（sampling）不能提供 100% 置信度；(2) 确定性方法仅支持单时序简单聚合（SUM, AVG），不支持涉及多个独立压缩时序的复杂表达式（如 correlation, cross-correlation）。且没有研究过不同压缩函数族对误差保证质量的影响。

Innovation:
1. 为每个压缩段预计算 1-3 个误差度量（$\|\varepsilon_T\|_2$, $\|f_T\|_2$, $\gamma_T$），通过误差度量传播计算任意 TSA 表达式的紧致确定性误差界
2. 识别出 Vector Space (VS) 和 Linear Scalable Family (LSF) 两类函数族，能产生振幅无关（Amplitude Independence, AI）的高质量误差保证
3. OS（Optimal Segment Combination）算法——在 misaligned segments 场景下找到使误差界最小的最优段组合
4. VS 正交互补优化：$\langle \varepsilon_T, f_T \rangle = 0$ 消除信号振幅对误差界的影响
5. LSF 平移不变性：将不对齐场景中的正交优化扩展到 LSF 族
6. 使用标准正交基（orthonormal basis）将函数距离计算从 $O(n)$ 降至 $O(\dim(\mathcal{F})^3)$

Technical Effect:
- AI 误差保证非常紧致：仅比真实误差大 1.08x-1.11x（SW 场景）
- LSF (polynomial) 的误差保证比 ANY (Gaussian) 小 10x-160x
- OS 比简单 IS 策略小约 5x（同时运行时间接近）
- 查询速度比原始数据快 3 个数量级（1000x 压缩比时）
- 提供确定性（100% 置信度）保证所需空间/时间少于 sampling 的 95%/99% 置信度保证

Applicable Scenario:
- 大规模 IoT 时序数据的近似分析
- 需要 100% 置信度误差保证的金融/工业场景
- 需要 correlation/cross-correlation 等跨时序分析的场景

Potential Patent Keywords:
- Deterministic Error Guarantees over Compressed Time Series / 压缩时序确定性误差保证
- Error Measure Propagation / 误差度量传播
- Amplitude Independence (AI) Property / 振幅无关性质
- Linear Scalable Family (LSF) / 线性可伸缩函数族
- Optimal Segment Combination (OS) / 最优段组合
- Orthonormal Basis Function Distance Computation / 标准正交基函数距离计算

---

# Implementation Hints

Core Modules:
1. Segmentation module (FL, SW)
2. Estimation function selection (Eq. 1 minimization)
3. Error measure computation ($\|\varepsilon_T\|_2$, $\|f_T\|_2$, $\gamma_T$)
4. Error guarantee computation engine (propagation + TSA decomposition)
5. OS (Optimal Segment Combination) algorithm
6. Orthonormal basis transformation for efficient computation

External Dependencies: Not mentioned in paper

Implementation Notes:
- 估计函数系数存储在 orthonormal basis 中（而非 standard basis）以实现 $O(\dim(\mathcal{F})^3)$ 高效计算
- VS 中 $\gamma_T = 0$ 可省略存储（正交投影性质）
- LSF 中 $\|f_T\|_2$ 可省略（函数距离可用系数差计算）
- 压缩时不需要存储分段算法标识符

Known Difficulties:
- Misaligned segments 的 Formula 4 $1\textcircled{1}$ 中的 $\|f_{T_2|_{[a_i^1, b_i^1]}} - f^*_{T_i^1}\|_2$ 需要 orthonormal basis 下的高效计算
- OS 算法的 tightness 保证（需要证明最优性）
- 不同函数族 group（ANY/VS/LSF）的正确判断和分类
- 误差度量传播的正确递归

Edge Cases:
- Aligned segments 时 Formula 5 的差值项 $\|f_{T_2|_{[a_i^1, b_i^1]}} - f^*_{T_i^1}\|_2 = 0$
- Cross-correlation 导致 Shift 产生的人工 misalignment
- 小段域与多个覆盖段的交互

Memory Considerations:
- 每 segment 存储 $\dim(\mathcal{F})$ 个系数 + 1-3 个误差度量
- VS 中少存 $\gamma_T$（=0）
- LSF 中少存 $\|f_T\|_2$

---

# Mapping to C++ Components

Suggested Classes:
- `CompressedTimeSeries`：压缩时序表示
- `SegmentCompression`：段压缩（估计函数 + 误差度量）
- `ErrorGuaranteeEngine`：误差保证计算引擎
- `SegmentCombiner`：OS 算法
- `TSAParser`：TSA 表达式解析器
- `OrthonormalBasis`：标准正交基变换

Suggested Structs:
- `SegmentRepr`：$\{a, b, coefficients, errorMeasures\}$
- `ErrorMeasures`：$\{\|\varepsilon\|_2, \|f\|_2, \gamma\}$
- `SegmentCombination`：$\{[a, b]\}$ 段组合
- `TSAExpr`：TSA 表达式 AST node

Suggested Enums:
- `FunctionFamily`：$\{POLY\_1, POLY\_2, GAUSSIAN, TRIG, ...\}$
- `FamilyGroup`：$\{ANY, VS, LSF\}$
- `TSAOperator`：$\{SUM, CONSTANT, SHIFT, ADD, SUB, MUL\}$

Suggested Interfaces:
- `ICompressionFunction`：压缩函数接口
- `ISegmentationAlgorithm`：分段算法接口
- `IErrorPropagator`：误差传播接口

Suggested Modules:
- `segmentation`：分段模块
- `compression`：压缩模块
- `error_guarantee`：误差保证计算模块
- `os_combiner`：最优段组合模块
- `orthonormal_basis`：标准正交基模块

---

# Reproduction Difficulty

Difficulty: Medium-Hard

Reason: 误差保证的数学推导复杂（Formula 2-5 的证明在 appendix 中）；orthonormal basis 的实现 $O(\dim(\mathcal{F})^3)$ 需要线性代数背景；OS 算法的 tightness 证明非平凡

Main Bottlenecks:
- 三个 function family groups（ANY/VS/LSF）的正确实现和判断
- OS 算法对 tightness 的保证（需要 appendix E 的证明）
- Formula 5 中函数距离的 $O(\dim^3)$ 高效计算（需要 appendix H 的 orthonormal basis 变换）
- 误差度量传播的完整实现和递归展开

Missing Details in Paper:
- Orthonormal basis transformation 的具体算法（appendix H 未提供全文）
- IS/OS tightness proofs（appendix E, G 未提供全文）
- 分段算法的具体实现参数
- 高斯函数的误差度量计算细节

---

# One Sentence Summary

Plato 首次为任意复合时序分析表达式提供紧致确定性误差保证，通过预计算 3 种误差度量并识别 VS/LSF 函数族实现振幅无关（AI）的高质量误差界，在 misaligned 场景下仅比真实误差大约 10%。

---

# Extraction Quality Checklist

- [x] 所有公式已提取（21 formulas——Equation 1, Formula 2-5, Table 1 完整公式, Table 4 完整公式, Lemma 1, Definition 1, Lemma 2, 以及所有 error measure 和 inner product 定义）
- [x] 所有算法已提取（Algorithm 1: OS）
- [x] 所有数据结构已提取（4 data structures）
- [x] 所有实验参数已提取
- [x] 所有 Baseline 已提取（4 baselines/configurations）
- [x] 所有评价指标已提取（4 metrics）
- [x] 所有时序特征已提取
- [x] 未使用论文外推测
