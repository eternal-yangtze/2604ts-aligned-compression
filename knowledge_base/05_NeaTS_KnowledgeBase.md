# Paper Metadata

Title: Learned Compression of Nonlinear Time Series With Random Access

Authors: Andrea Guerra, Giorgio Vinciguerra, Antonio Boffa, Paolo Ferragina

Year: 2025

Venue / Journal / Conference: IEEE 41st International Conference on Data Engineering (ICDE 2025)

DOI (if available): 10.1109/ICDE65448.2025.00122

Keywords: Data Compression, Compressed Data Structures, Time Series, Piecewise Nonlinear Functions

---

# Problem Definition

论文解决什么问题？
- 现有通用压缩器（Xz, Zstd）压缩率高但不支持高效随机访问；专用时序压缩器速度快但牺牲压缩率和随机访问。所有方法都忽视了时间序列的非线性趋势特征。

输入是什么？
- 时间序列 $T = [(x_1, y_1), (x_2, y_2), ..., (x_n, y_n)]$，$x_k \in \mathbb{N}$（timestamp），$y_k \in \mathbb{Z}$（integer values after scaling）

输出是什么？
- 压缩表示 $\langle S, B, O, C, K, P \rangle$（包括分段边界、函数种类、参数、corrections、误差界）

目标优化什么指标？
- 压缩率（compression ratio）；解压速度；随机访问效率；支持 lossless 和 lossy 两种模式

约束条件是什么？
- 值必须是整数（浮点数可通过乘 $10^x$ 转换为整数）；随机访问需要 $O(\min(\log m, \log\frac{n}{m}))$ 或 $O(1)$ 时间

论文假设了哪些前提？
- 时序值可乘以 $10^x$ 转为整数；timestamp 映射为 $1,...,n$；时序趋势可用线性和非线性函数描述；函数需满足 Theorem 1 条件（2 参数 + 变换后可化为线性不等式）

---

# Core Idea

将多种非线性函数（指数、幂、对数、二次、根式、高斯等）的 $\varepsilon$-approximation 统一归约为 O'Rourke 线性算法，通过最短路径图划分（Algorithm 1）选择最优函数类型和 $\varepsilon$ 的组合，配合 succinct data structures 实现高压缩率、快速随机访问的 lossless/lossy 压缩器。

---

# Data Structure

## DS1: NeaTS Compressed Encoding Tuple
Name: NeaTS encoding $\langle S, B, O, C, K, P \rangle$

Purpose: 完整的压缩时序表示

Stored Fields:
- $S[1, m]$：每个 fragment 的起始位置（Elias-Fano 编码）
- $B[1, m]$：每个 fragment 的 corrections bit size $= \lceil\log(2\varepsilon_i + 1)\rceil$
- $O[1, m+1]$：corrections 的累计 bit offset（Elias-Fano）
- $C[1, O[m+1]]$：corrections bit string（y_k - floor(f(x_k)) packed array）
- $K[1, m]$：函数种类标识（wavelet tree）
- $P_f$（per function kind $f$）：拼接的参数数组

Relationships with Other Structures: $S.\text{rank}(k)$ 定位 fragment index

Update Mechanism: Algorithm 1 输出后一次性构建

Memory Characteristics: 所有数组使用刚好够用的 bit size

## DS2: Convex Polygon $P_k$ (in O'Rourke algorithm)

Name: Convex Polygon of feasible parameters

Purpose: 维护 $\varepsilon$-approximation 的可行参数 $(m, b)$ 集合

Stored Fields: 由半平面交集定义的凸多边形

Relationships with Other Structures: 每步新增数据点缩小 $|P_k|$

Update Mechanism: 每个数据点添加两个半平面约束，$O(1)$ amortized

Memory Characteristics: $O(\text{edges})$

## DS3: Graph $G$ (for shortest-path partitioning)

Name: Graph $G$ with $n+1$ nodes

Purpose: 将时序划分为最优非线性 $\varepsilon$-approximation fragments

Stored Fields:
- Nodes: $1, ..., n+1$
- Edges: $(i, j)$ 带权重 $w_{f,\varepsilon}(i, j)$，表示 fragment $T[i, j-1]$ 用 $(f, \varepsilon)$ 压缩的 bit 成本
- 每个 fragment 同时产生 prefix/suffix edges

Relationships with Other Structures: 最短路径给出最优划分

Update Mechanism: Algorithm 1 在线构建

Memory Characteristics: 仅维护当前 node 的重叠 edges

---

# Compression Algorithm

Algorithm Name: NeaTS（lossless）/ NeaTS-L（lossy）

Input: Time series $T[1, n]$，函数集合 $\mathcal{F}$，误差界集合 $\mathcal{E}$

Output: Compressed representation（lossless）或 piecewise nonlinear $\varepsilon$-approximation（lossy）

Compression Type: Learned Compression / Piecewise Approximation（非线性函数族）

Workflow:
1. 对每个 $(f, \varepsilon)$ 对，运行 Theorem 1 算法计算最长的 $\varepsilon$-approximation fragment
2. Algorithm 1：构建 graph $G$，对 nodes $1,...,n$ 依次 relax prefix/suffix edges
3. 最短路径回溯得到最优 fragment 划分
4. 对 lossless：存储参数 + corrections（$\lceil\log(2\varepsilon+1)\rceil$ bits each）；对 lossy：仅存储参数

Time Complexity: $O(|\mathcal{F}||\mathcal{E}|n)$；当 $|\mathcal{F}| = O(1)$（固定数量函数族）且 $|\mathcal{E}| = O(\log \Delta)$（$\Delta$ 为值域范围）时，简化为 $O(n \log \Delta)$

Space Complexity: $O(n)$（compression），$O(m)$ fragments after compression

---

# Algorithm Variants

## Variant 1: NeaTS-L (Lossy)
- Difference from Main Algorithm: 丢弃 corrections，仅存储函数参数。实现上 $\mathcal{E} = \{\varepsilon\}$（单一误差界），边权重 $w_f(i, j) = \kappa_f$（仅函数参数 bit 大小），压缩时间复杂度 $O(|\mathcal{F}|n) = O(n)$（若 $|\mathcal{F}| = O(1)$）
- Advantages: 更高压缩率
- Disadvantages: 有损（但 $\varepsilon$ bounded max-error）
- Applicable Scenario: 允许 $\varepsilon$ 误差的近似分析

## Variant 2: NeaTS (Lossless)
- Difference from Main Algorithm: 保留 corrections in packed arrays
- Advantages: 无损恢复原始数据
- Disadvantages: 额外存储 corrections
- Applicable Scenario: 需要精确分析

---

# Time-Series Specific Features

Error Bound Type: Absolute（$l_\infty$-error / max-error）

Error Bound Formula: $|f(x_k) - y_k| \leq \varepsilon$ for all $k$ in fragment

Streaming Support: Not Supported（Algorithm 1 需要扫描全序列构建 graph）

Streaming Mechanism: Not mentioned in paper

Window Size: Not applicable（segment 变长）

Batch Size: Not applicable

Segment Granularity: Adaptive（variable-size fragments）

Lossless or Lossy: Both supported（NeaTS lossless + NeaTS-L lossy）

Out-of-Order Data Support: Not Supported

Handling Strategy: Not mentioned in paper

Online Update Support: Not Supported

Concept Drift Handling: Not mentioned in paper

Missing Value Handling: Not mentioned in paper

---

# Query Algorithm

## Query 1: Random Access (Algorithm 3)

Algorithm Name: Random Access in NeaTS

Input: Index $k$，NeaTS encoding

Output: $T[k]$ value

Workflow:
1. $i := S.\text{rank}(k)$ — locate fragment
2. Decode fragment boundaries, function kind $f$, parameters, correction bit size $b$
3. Compute $\tilde{y} := \lfloor f(k) \rfloor$
4. Bit-offset: $o := O[i] + (k - start) \cdot b$
5. Return $\tilde{y} + \text{int}(C[o, o+b-1])$

Time Complexity: $O(\min(\log m, \log\frac{n}{m}))$（dominated by $S.\text{rank}$）；$O(1)$ with bitvector rank/select

Space Complexity: Constant per access

## Query 2: Full Decompression (Algorithm 2)

Algorithm Name: Full Decompression in NeaTS

Purpose: 解压全部时序值

Workflow: 遍历所有 $m$ 个 fragment，对每个 fragment 内的每个 $k$ 计算 $f(k)$ 加 correction

Time Complexity: $O(n)$

---

# Query Capability Matrix

Point Query: Supported（Random Access, Algorithm 3）

Range Query: Supported（通过 random access + scan）

Aggregation Query: Not mentioned in paper

Similarity Search: Not mentioned in paper

Whole Sequence Matching: Not mentioned in paper

Subsequence Matching: Not Explicitly Supported（Range query 在 NeaTS 中是值检索，非模式匹配语义）

kNN Query: Not mentioned in paper

Top-k Query: Not mentioned in paper

Online Query: Supported（随机访问）

Streaming Query: Not Supported

---

# Index Structure

Index Name: Elias-Fano encoded $S$ array + Wavelet Tree $K$

Purpose: 快速 random access 定位 fragment

Node Structure:
- $S$：Elias-Fano encoded increasing integer sequence（fragment start positions）
- $K$：Wavelet tree over alphabet $\{1, ..., |\mathcal{F}|\}$

Stored Metadata: Fragment boundaries, function kind, parameters

Insertion Procedure: 压缩时一次性构建

Deletion Procedure: Not mentioned in paper

Update Procedure: Not mentioned in paper

Search Procedure: $S.\text{rank}(k)$ 定位 fragment

Complexity Analysis: $S.\text{rank}$: $O(\min(\log m, \log\frac{n}{m}))$；$K.\text{rank}_f$: $O(\log|\mathcal{F}|) = O(1)$

Memory Layout: Compressed Elias-Fano (compact) + Wavelet tree + packed arrays

---

# Mathematical Formulas

## Formula 1: $\varepsilon$-approximation Definition (Definition 2)

LaTeX:
$$|f(x_k) - y_k| \leq \varepsilon, \quad \forall k = i, ..., j$$

Meaning: 函数 $f$ 在 fragment $T[i, j]$ 上的每个数据点的近似误差不超过 $\varepsilon$

Where Used: Section II

## Formula 2: Linear Inequality for O'Rourke Algorithm

LaTeX:
$$b \leq (-x_k)m + y_k + \varepsilon, \quad b \geq (-x_k)m + y_k - \varepsilon$$

Meaning: 线性 $\varepsilon$-approximation 约束转化为 $(m, b)$ 空间中的半平面

Where Used: Section II

## Formula 3: Theorem 1 Condition — Transformed Inequality

LaTeX:
$$\alpha_k \leq t_k m + b \leq \omega_k$$

Meaning: 将任意 2-parameter function $f(x_k)$ 的 $\varepsilon$ 约束变换为线性形式。需满足 Theorem 1 三个条件：(1) $\alpha_k, t_k, \omega_k$ 可从 $\varepsilon$ 和 $T[k]$ 在 $O(1)$ 时间内计算；(2) $m = \phi(\theta_1), b = \psi(\theta_2)$，且 $\phi, \psi$ 可逆（invertible）；(3) $t_k$ 是 $x_k$ 的正单调递增函数（positive increasing function of $x_k$）。

Where Used: Section III-A, Theorem 1

## Formula 4: Exponential Function Transformation

LaTeX:
$$\underbrace{\ln(y_k - \varepsilon)}_{\alpha_k} \leq \underbrace{x_k}_{t_k}\underbrace{\theta_1}_{m} + \underbrace{\ln\theta_2}_{b} \leq \underbrace{\ln(y_k + \varepsilon)}_{\omega_k}$$

Meaning: $f(x) = \theta_2 e^{\theta_1 x}$ 变换为 Theorem 1 形式

Where Used: Section III-A

## Formula 5: Edge Weight in Partition Graph

LaTeX:
$$w_{f,\varepsilon}(i, j) = (j - i)\lceil\log(2\varepsilon + 1)\rceil + \kappa_f$$

Meaning: fragment $T[i, j-1]$ 用 $(f, \varepsilon)$ 压缩的 bit cost

Variables:
- $\kappa_f$：函数参数 + metadata 的 bit 数
- $(j-i)$：corrections 数量

Where Used: Section III-B

## Formula 6: Correction Storage

LaTeX:
$$c_k = y_k - \lfloor f(x_k) \rfloor, \quad \text{stored in } \lceil\log(2\varepsilon + 1)\rceil \text{ bits each}$$

Meaning: lossless recovery: $y_k = \lfloor f(x_k) \rfloor + c_k$

Where Used: Section II

## Formula 7: Value Range Bound on $\mathcal{E}$

LaTeX:
$$\mathcal{E} = \{0, 2^1, 2^2, ..., 2^{\lceil\log \Delta\rceil}\}, \quad \Delta = \max y - \min y + 1$$

Meaning: 仅需考虑 exponential step 的 $\varepsilon$ 值，因为更大的 $\varepsilon$ 不划算

Where Used: Section III-B

## Formula 8: Prediction Position (Random Access)

LaTeX:
$$o = O[i] + (k - \text{start}) \cdot b, \quad \text{return } \tilde{y} + \text{int}(C[o, o+b-1])$$

Meaning: 随机访问时 correction bit-offset 计算

Where Used: Algorithm 3

---

# Pseudocode

**Memory State 定义：** 算法执行过程中需要长期保持的持久化状态变量（如缓冲区、哈希表、游标等）。

**统一状态空间（六篇论文通用）：IDLE / READY / BUILDING / BUFFERING / PROCESSING / UPDATING / DONE / ERROR**

## Algorithm 1: Partitioning with NeaTS

Purpose: 将时序划分为最优非线性 $\varepsilon$-approximation fragments

Input: $T[1, n]$, $\mathcal{F}$, $\mathcal{E}$

Output: 最优 fragment 划分序列

Memory State:
| 持久化状态变量 | 类型 | 状态 |
|---|---|---|
| $distance[1, n+1]$：最短路径上界 | real[] | PROCESSING |
| $previous[1, n+1]$：前驱节点 | (int, Fragment)[] | PROCESSING |
| $J_{f,\varepsilon}$：当前 $(f, \varepsilon)$ 的最长 fragment | Fragment | PROCESSING |

Procedure:
```
distance[1, n+1] := [inf, ..., inf]
previous[1, n+1] := [NULL, ..., NULL]
for each (f, eps) in F x E do
    J_{f,eps}.start := -inf
    J_{f,eps}.end := -inf
    J_{f,eps}.params := NULL
for k := 1 to n do
    for each (f, eps) in F x E do
        if J_{f,eps}.end <= k then
            J_{f,eps} := MAKEAPPROXIMATION(T, k, f, eps)
        else
            i := J_{f,eps}.start  // Relax prefix edge (i, k)
            if distance[k] > distance[i] + w_{f,eps}(i, k) then
                distance[k] := distance[i] + w_{f,eps}(i, k)
                previous[k] := (i, J_{f,eps})
    for each (f, eps) in F x E do
        j := J_{f,eps}.end  // Relax suffix edge (k, j)
        if distance[j] > distance[k] + w_{f,eps}(k, j) then
            distance[j] := distance[k] + w_{f,eps}(k, j)
            previous[j] := (k, J_{f,eps})
result := empty dynamic array
k := n + 1
while k != 1 do
    result.PUSHFRONT(previous[k])
    k := first element of previous[k]
return result
```

Time Complexity: $O(|\mathcal{F}||\mathcal{E}|n) = O(n \log \Delta)$

Space Complexity: $O(n)$

---

# Experimental Setup

Hardware:
- CPU: Intel Xeon Gold 6140M
- Memory: 1.17 TiB RAM
- Disk: Not mentioned in paper
- GPU: Not mentioned in paper
- Network: Not mentioned in paper

Software:
- Operating System: CentOS 7
- Compiler: GCC 13.2.1
- Programming Language: C++23
- Library: std::experimental::simd (vector instructions), sdsl, sux (succinct data structures)

Parameters:

| 参数名称 | 默认值 | 参数含义 |
|---|---|---|
| Function kinds $\mathcal{F}$ | {linear, exponential, quadratic, radical} (4 kinds) | 近似函数类型 |
| $\mathcal{E}$ size | $O(\log \Delta)$ | Error bounds set |
| Fractional digit scaling | multiply by $10^x$ | 浮点数转整数 |
| Model selection | Sample-based pre-selection | 加速压缩速度 ~10x |

Parameter Tuning Range: $\mathcal{E}$ 通过 $\{0, 2^1, ..., 2^{\lceil\log\Delta\rceil}\}$ 确定

Random Seed: Not mentioned in paper

Run Count: Not mentioned in paper

Warm-up Count: Not mentioned in paper

Evaluation Protocol: 16 个真实数据集 + 5 general-purpose compressors + 7 special-purpose compressors + 2 lossy compressors

---

# Dataset Characteristics

Dataset names and details (16 total): IT (IR-bio-temp, 477M), US (Stocks-USA, 282M), ECG (226M), WD (Wind-direction, 199M), AP (Air-pressure, 138M), LON/LAT (Geolife, 25M each), DP (Dewpoint-temp, 5M), CT (City-temp, 3M), DU (PM10-dust, 334K), BW/BT (Basel wind/temp, 130K), BM (Bird-migration, 18K), BP (Bitcoin-price, 7K), UK (Stocks-UK, 59M), GE (Stocks-DE, 43M)

All real-world datasets. Download info: references in paper [14-17, 53-64]

---

# Parameter Sensitivity

Most Sensitive Parameter: $\mathcal{F}$ (function kinds selection)

Reason: 不同数据集对不同函数族的适应度不同——4 种函数（linear, exponential, quadratic, radical）在实验中足够

Sensitivity Experiment: Not as formal parameter sweep（通过 model selection 筛选有效 $(f, \varepsilon)$ 对）

Key Observation: Model selection 将压缩速度提升一个数量级，对压缩率影响很小

---

# Evaluation Metrics

## Metric 1: Compression Ratio
- Formula: $\frac{\text{compressed size}}{\text{original size}}$
- Meaning: 压缩效率
- Optimization Goal: Minimize

## Metric 2: Decompression Speed
- Formula: 吞吐量 (GB/s or values/s)
- Meaning: 全量解压速度
- Optimization Goal: Maximize

## Metric 3: Random Access Time
- Formula: 单点访问时间
- Meaning: 随机访问效率
- Optimization Goal: Minimize

## Metric 4: MAPE (for lossy)
- Formula: Mean Absolute Percentage Error
- Meaning: 有损近似的准确度
- Optimization Goal: Minimize

---

# Baselines

(Summarized — 5 general-purpose: Xz, Brotli, Zstd, Lz4, Snappy; 7 special-purpose: Chimp, Chimp128, TSXor, DAC, Gorilla, LeCo, ALP; 2 lossy: PLA [36], AA [30,31])

---

# Innovation Extraction

Existing Limitation: 现有压缩器无法利用时序中的非线性趋势；通用压缩器不支持随机访问；专用压缩器牺牲压缩率换速度

Innovation: (1) 将多种非线性函数的 $\varepsilon$-approximation 统一归约为 O'Rourke 线性算法；(2) 最短路径图划分算法同时选择最优函数类型和 $\varepsilon$；(3) Succinct data structures 实现高效随机访问

Technical Effect: Lossy 压缩率比 PLA 提升 7%、比 AA 提升 12%；lossless 压缩率在 14/16 数据集上优于所有专用压缩器；随机访问快 3 个数量级

Applicable Scenario: 需要高压缩率 + 快速随机访问 + lossless/lossy 灵活切换的时序存储场景

Potential Patent Keywords: Nonlinear Time Series Compression, $\varepsilon$-approximation with Multiple Function Families, Optimal Fragment Partition via Shortest Path, Random Access Compressed Time Series

---

# One Sentence Summary

NeaTS 首次将多种非线性函数（指数、幂、对数、二次、根式等）的 error-bounded 近似统一为 O'Rourke 算法实例，通过最短路径划分同时优化函数类型和误差界选择，配合 succinct data structures 实现高压缩率下的快速随机访问。

---

# Extraction Quality Checklist

- [x] 所有公式已提取（8 formulas）
- [x] 所有算法已提取（Algorithm 1, 2, 3）
- [x] 所有数据结构已提取
- [x] 所有实验参数已提取
- [x] 所有 Baseline 已提取
- [x] 所有评价指标已提取
- [x] 未使用论文外推测
