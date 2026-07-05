# Paper Metadata

Title: leSAX Index: A Learned SAX Representation Index for Time Series Similarity Search

Authors: Guozhong Li, Byron Choi, Rundong Zuo, Sourav S Bhowmick, Jianliang Xu

Year: 2025

Venue / Journal / Conference: IEEE 41st International Conference on Data Engineering (ICDE 2025)

DOI (if available): 10.1109/ICDE65448.2025.00152

Keywords: Time Series Similarity Search, Learned SAX Representation, Learned Index

---

# Problem Definition

论文解决什么问题？
- 现有 iSAX-based 索引依赖手工设计的近似技术（PAA、SAX），存在三大问题：(1) 仅捕获局部信息；(2) z-normalization 导致 iSAX 表示空间利用率不足 50%；(3) 查询时间变异性大。且 learned index 尚未被应用于时序相似性搜索。

输入是什么？
- 查询时间序列 $Q$；正整数 $K$（最近邻数量）；时间序列数据集 $\mathcal{D} = \{\mathbf{T}_1, ..., \mathbf{T}_M\} = \mathbb{T}_{M \times N}$

输出是什么？
- $K$ 个最近邻集合 $\mathcal{A} = \{S_1, S_2, ..., S_K\} \subseteq \mathcal{D}$

目标优化什么指标？
- 查询时间（越低越好）；同时保证精确 KNN 结果

约束条件是什么？
- 支持 z-normalized 和 non-z-normalized 数据；距离度量主要是 Euclidean distance（可扩展至 DTW）

论文假设了哪些前提？
- 时间序列可以用低维 SAX-like 二进制表示进行索引；learned index（如 CDF 拟合）可以加速一维有序键的查找；leSAX 表示可以通过神经网络学习以保持原始序列的形状和相似性

---

# Core Idea

用两阶段神经网络 SAXnet 学习充分利用表示空间的 learned SAX representation（leSAX），在此基础上构建 spillover 结构的 leSAX index（leSAX tree + learned index），通过 redistribution 使叶节点近均匀分布以拟合线性 CDF，实现 learned index 对时序相似性搜索的首次高效应用。

---

# Data Structure

## DS1: leSAX Representation

Name: leSAX representation / $\text{leSAX}_i \in \{0,1\}^{S \cdot B}$

Purpose: 二进制表示，用于索引和距离下界计算，充分利用表示空间（不受 z-normalization 限制）

Stored Fields: $S \times B$ 个 bit 值（$S$ 为 subsequences 数，$B$ 为每 subsequence 的 bits 数）

Relationships with Other Structures: leSAX tree 的叶节点按 leSAX order 排序

Update Mechanism: 通过 SAXnet 网络一次性生成（训练后固定）

Memory Characteristics: 每序列 $S \cdot B$ bits（默认 $S=4, B=4$，即 16 bits = 2 bytes）

## DS2: leSAX Tree (LTREE)

Name: leSAX tree / $LTREE = (r, V, E)$

Purpose: 按 leSAX order 组织 leSAX representations 的树形索引

Stored Fields:
- Root $r$：树根节点
- Internal nodes：按 leSAX representation 前缀（含 * wildcard）组织
- Leaf nodes $v_i$：存储原始时间序列集合 $\Phi_i$；按 leSAX order 排序
- 叶节点填充因子 $X \in [S, S \cdot B]$
- 最大叶节点数 $2^X$（完整树为 $2^{S \cdot B}$）
- 最大深度 $1 + S(B-1)$
- 叶节点均值 $\mu = \frac{M}{2^X}$，标准差 $\sigma = \sqrt{\frac{\sum(v_i.\text{size} - \mu)^2}{2^X}}$

Relationships with Other Structures: 与 learned index 形成 spillover 结构

Update Mechanism: 通过 INITLTREE 初始化，通过 REDISTLTREE 进行 split/merge 重分布

Memory Characteristics: 叶节点最多 $2^{S \cdot B}$ 个（默认 $S=4, B=4$ 时最多 65,536 个）

## DS3: Learned Index Model ($f_l(x)$)

Name: Learned Index Model

Purpose: 拟合 leSAX representations 的 CDF，直接预测查询 leSAX 在树中的位置，绕过树遍历

Stored Fields: 模型参数（单个/简单模型，因为 redistribution 后 CDF 近似线性）

Relationships with Other Structures: 与 leSAX tree 组成 spillover 结构——learned index 预测成功则跳过树，失败则 fallback 到树

Update Mechanism: 在 LTREE 构建后训练

Memory Characteristics: 简单模型，存储开销小

## DS4: Priority Queue (候选队列)

Name: Priority Queue $Q$

Purpose: 维护 KNN 查询中的候选邻居

Stored Fields: 按距离排序的 $(candidate, distance)$ 对

Relationships with Other Structures: KNN 查询算法中使用

Update Mechanism: 搜索过程中动态更新

Memory Characteristics: 最大大小 $K$

## DS5: SAXnet (两阶段神经网络)

Name: SAXnet

Purpose: 学习 leSAX representation——保持时序形状和相似性，充分利用表示空间

Stored Fields:
- Stage 1: Autoencoder（$f_e(\cdot)$ encoder + $f_d(\cdot)$ decoder）——Latent representation learning
- Stage 2: Hashing network（$f_{he}(\cdot)$ hashing encoder + $f_{hd}(\cdot)$ hashing decoder）——leSAX representation learning
- Architecture: LayerNorm → ConvLayer → MaxPool → Linear → Tanh → Linear → LayerNorm → LeakyReLU → Stacked Dilated ResBlocks

Relationships with Other Structures: 输入原始时间序列，输出 leSAX representation

Update Mechanism: 两阶段分别训练（先训练 autoencoder，再训练 hashing network）

Memory Characteristics: 深度学习模型参数

---

# Compression Algorithm

Not mentioned in paper（leSAX 是索引方法，不是压缩算法；leSAX representation 可视为一种降维表示，但目的不是压缩而是索引）

---

# Algorithm Variants

Not mentioned in paper（leSAX index 设计为统一框架，但支持 multi-layer 扩展处理超大叶节点）

---

# Time-Series Specific Features

Error Bound Type: None（non-lossy indexing，保证 exact KNN 结果）

Error Bound Formula: Not applicable

Streaming Support: Not Supported

Streaming Mechanism: Not mentioned in paper

Window Size: Not applicable

Batch Size: SAXnet 训练 batch size = 1024

Segment Granularity: Fixed（$S$ 个等长子序列，默认 $S=4$）

Lossless or Lossy: Lossless（索引层面——叶节点存储原始序列，搜索保证精确结果）

Out-of-Order Data Support: Not mentioned in paper

Online Update Support: Not Supported（SAXnet 需要离线训练，索引需要 bulk loading）

Concept Drift Handling: Not Supported

Missing Value Handling: Not mentioned in paper

---

# Query Algorithm

## Query 1: Exact KNN Query on leSAX Index (Algorithm 6)

Algorithm Name: Exact KNN Query on leSAX Index

Input: 查询 $q$，正整数 $K$，LTREE，SAXnet，$S$，$B$

Output: $\mathcal{P}$：exact top-$K$ nearest neighbors

Workflow:
1. 初始化优先队列 $Q$（最大 $K$）
2. $\text{leSAX}_i = \text{SAXnet}(q, S, B)$
3. 若 learned index 可用且匹配：$Q = \text{LEARNED\_INDEX.predict}(\text{leSAX}_i)$
4. 否则：$Q = \text{LTREE.search}(\text{leSAX}_i)$
5. 若 $Q.\text{size} < K$ 或未找到精确结果：向左右邻居扩展（$\text{leSAX}_{i+1}$，$\text{leSAX}_{i-1}$）
6. 当 $Q.\text{maxDist} < \text{getMinDist}(\text{child node})$ 时确认精确结果
7. 对候选计算精确距离，排序取 top-K

Time Complexity: $O(\log 2^{S \cdot B} + \frac{M}{2^{S \cdot B}})$

Space Complexity: $O(K)$

---

# Query Capability Matrix

Point Query: Supported（special case of range query when $r=0$）

Range Query: Supported

Aggregation Query: Not mentioned in paper

Similarity Search: Supported（KNN search，核心支持类型）

Whole Sequence Matching: Supported（基于 Euclidean distance 的全序列匹配）

Subsequence Matching: Not mentioned in paper

kNN Query: Supported（核心支持类型）

Top-k Query: Supported（$K$ 可配置）

Online Query: Not mentioned in paper

Streaming Query: Not Supported

Average Complexity: $O(\log 2^{S \cdot B} + \frac{M}{2^{S \cdot B}})$

Worst-case Complexity: $O(\log 2^{S \cdot B} + \frac{M}{2^{S \cdot B}})$（需要搜索相邻节点时）

---

# Index Structure

Index Name: leSAX Index (spillover structure)

Purpose: 将 learned index 与 leSAX tree 结合，learned index 预测成功时绕过树直接定位，失败时 fallback 到树

Node Structure:
- leSAX tree：internal nodes 按 leSAX 前缀（含 *）组织；leaf nodes 存储原始时间序列
- Learned index model：单个简单模型拟合 CDF
- Multi-layer：大叶节点可递归构建额外层

Stored Metadata:
- leSAX tree 结构参数（$S, B, X$）
- 叶节点填充因子的成本模型最优值 $X$
- Learned index model 参数
- 3-σ rule 阈值（$\mu \pm 3\sigma$）

Insertion Procedure:
1. SAXnet 训练（两阶段）
2. INITLTREE：用 SAXnet 生成所有序列的 leSAX，按 leSAX order 定位叶节点，bulk loading
3. REDISTLTREE：split（过大节点）/ merge（过小节点）直到满足 near-uniform distribution
4. 训练 learned index model

Deletion Procedure: Not mentioned in paper

Update Procedure: Not mentioned in paper

Search Procedure: 见 Query Algorithm（Algorithm 6）——spillover 模式

Complexity Analysis:
- Index building: $O(M \cdot f(S \cdot B))$（SAXnet 主导）
- INITLTREE: $O(2^{S \cdot B}) + O(M \cdot f(S \cdot B)) + O(M)$
- REDISTLTREE: $O(Y \cdot |\Phi_p| + Z \cdot |C|)$，$Y+Z \leq 2^X \leq 2^{S \cdot B}$
- Query: $O(\log 2^{S \cdot B} + M / 2^{S \cdot B})$

Memory Layout: leSAX representations (2 bytes per series) + leSAX tree + learned index model

---

# Definitional Constants: SAX Breakpoints

以下 tables 来自原始 SAX 论文 (Lin et al., 2003)，是 SAX 符号化编码的定义性常量。标准正态分布 $\mathcal{N}(0,1)$ 被分为等面积区域，breakpoints 为相邻区域的分界点。

| Alphabet Size $a$ | Breakpoints $\beta_1, \beta_2, ..., \beta_{a-1}$ |
|---|---|
| 3 | −0.43, 0.43 |
| 4 | −0.67, 0, 0.67 |
| 5 | −0.84, −0.25, 0.25, 0.84 |
| 6 | −0.97, −0.43, 0, 0.43, 0.97 |
| 7 | −1.07, −0.57, −0.18, 0.18, 0.57, 1.07 |
| 8 | −1.15, −0.67, −0.32, 0, 0.32, 0.67, 1.15 |
| 9 | −1.22, −0.76, −0.43, −0.14, 0.14, 0.43, 0.76, 1.22 |
| 10 | −1.28, −0.84, −0.52, −0.25, 0, 0.25, 0.52, 0.84, 1.28 |

Usage in iSAX/leSAX:
- PAA 将时序降维到 $S$ 个平均值
- 每个平均值 $\bar{v}$ 映射到 SAX symbol $s \in \{0, 1, ..., a-1\}$，其中 $\beta_{s} \leq \bar{v} < \beta_{s+1}$
- iSAX/leSAX 将每个 symbol 再编码为 $\lceil\log_2 a\rceil$ 个 bit（如 $a=4$ 时 $B=2$: $0 \to 00$, $1 \to 01$, $2 \to 10$, $3 \to 11$）
- leSAX 默认 $B=4$（每 subsequence 4 bits），对应 alphabet size $a = 2^4 = 16$，即 $\beta_1, ..., \beta_{15}$

Source: Lin, J., Keogh, E., Lonardi, S., & Chiu, B. (2003). A symbolic representation of time series, with implications for streaming algorithms. DMKD.

---

# Mathematical Formulas

## Formula 1 (Theorem 2): Unused iSAX Space Ratio

LaTeX:
$$Pr = \frac{2 \times 2^{S(B-1)}}{2^{S \cdot B}} = 2^{1-S}$$

Meaning: z-normalization 导致 iSAX 表示空间未使用比例（第一 bit 不能在所有子序列中相同）

Variables:
- $S$：子序列数（$S \geq 2$）
- $B$：每子序列 bit 数（$B \geq 1$）
- $Pr$：未使用空间比例（$\leq 50\%$ 因为 $S \geq 2$）

Where Used: Section III-A, Theorem 2

## Formula 2: LAE Loss Function

LaTeX:
$$\mathcal{L}_{AE} = \sum_{i=2}^{M} \mathcal{L}_{sim}(\mathbf{T}_i, \mathbf{T}_{i-1}) + \alpha \sum_{i=1}^{M} \mathcal{L}_{mse}(\mathbf{T}_i)$$
$$= \sum_{i=2}^{M} \left[\frac{f_e(\mathbf{T}_i) \cdot f_e(\mathbf{T}_{i-1})}{\|f_e(\mathbf{T}_i)\|_2 \cdot \|f_e(\mathbf{T}_{i-1})\|_2} - \frac{\mathbf{T}_i \cdot \mathbf{T}_{i-1}}{\|\mathbf{T}_i\|_2 \cdot \|\mathbf{T}_{i-1}\|_2}\right] + \alpha \frac{1}{2}\sum_{i=1}^{M} \|\mathbf{T}_i - f_d(f_e(\mathbf{T}_i))\|_2^2$$

Meaning: 第一阶段 autoencoder 训练 loss——保持 latent space 中的 cosine similarity 接近原始空间的 cos sim，同时最小化重构 MSE

Variables:
- $f_e(\cdot)$：encoder network
- $f_d(\cdot)$：decoder network
- $\alpha$：平衡超参数（default $\alpha = 1$）
- $\|\cdot\|_2$：L2-norm
- $\cdot$：inner product

Where Used: Section III-B-1

## Formula 3: LSAX Loss Function

LaTeX:
$$\mathcal{L}_{SAX} = \mathcal{L}_{bsim} + \beta \mathcal{L}_{entropy} + \gamma \mathcal{L}_{quantization}$$

Meaning: 第二阶段 hashing network 训练 loss——三部分：相似性保持 + 熵最大化 + 量化约束

Variables:
- $\beta$：平衡超参数（default $\beta = 0.01$）
- $\gamma$：平衡超参数（default $\gamma = 0.5$）

Where Used: Section III-B-2

## Formula 4: Lbsim Loss

LaTeX:
$$\mathcal{L}_{bsim} = \sum_{i=2}^{M}\left[\frac{f_{he}(\hat{\mathbf{T}}_i) \cdot f_{he}(\hat{\mathbf{T}}_{i-1})}{\|f_{he}(\hat{\mathbf{T}}_i)\|_2 \cdot \|f_{he}(\hat{\mathbf{T}}_{i-1})\|_2} - \frac{\hat{\mathbf{T}}_i \cdot \hat{\mathbf{T}}_{i-1}}{\|\hat{\mathbf{T}}_i\|_2 \cdot \|\hat{\mathbf{T}}_{i-1}\|_2}\right] + \lambda \frac{1}{2}\sum_{i=1}^{M} \|\hat{\mathbf{T}}_i - f_{hd}(f_{he}(\hat{\mathbf{T}}_i))\|_2^2$$

Meaning: leSAX 空间的相似性保持 loss——输入为 latent representation $\hat{\mathbf{T}} = f_e(\mathbf{T})$

Variables:
- $f_{he}(\cdot)$：hashing encoder
- $f_{hd}(\cdot)$：hashing decoder
- $\lambda$：平衡超参数
- 高效计算：$f_{he}(\hat{\mathbf{T}}_i) \cdot f_{he}(\hat{\mathbf{T}}_{i-1}) = S \cdot B - 2\|f_{he}(\hat{\mathbf{T}}_i) - f_{he}(\hat{\mathbf{T}}_{i-1})\|_1$

Where Used: Section III-B-2

## Formula 5: Lentropy Loss

LaTeX:
$$\mathcal{L}_{entropy} = \sum_{k=1}^{S \cdot B} \left\|\frac{1}{I}\sum_{i=1}^{I} b_i(k) - 0\right\|_2^2$$

Meaning: 鼓励每个 bit 有 50% 概率为 +1 或 -1，最大化 leSAX representation 的熵

Variables:
- $S \cdot B$：leSAX representation 长度
- $b_i(k)$：第 $i$ 个序列的第 $k$ 个 bit 值
- $I$：训练序列数
- Remark 1：若每个 bit 独立且 $p=50\%$，则熵最大化

Where Used: Section III-B-2

## Formula 6: Lquantization Loss

LaTeX:
$$\mathcal{L}_{quantization} = \sum_{i=2}^{M} \left\| |f_{he}(\hat{\mathbf{T}}_i)| - \mathbf{1} \right\|_1 + \left\| |f_{he}(\hat{\mathbf{T}}_{i-1})| - \mathbf{1} \right\|_1$$

Meaning: 量化 loss——将每个 bit 值约束到 $\{-1, 1\}$（实际索引中使用时 -1 转换为 0）

Variables:
- $|\cdot|$：absolute value
- $\mathbf{1}$：全 1 向量
- $\|\cdot\|_1$：L1-norm

Where Used: Section III-B-2

## Formula 7: Learned Index Training Loss

LaTeX:
$$\mathcal{L}_{index} = \sum_{(x,y)} \|f_l(x) - y\|_2^2$$

Meaning: learned index model 的 MSE 训练 loss

Variables:
- $x$：leSAX representation（search key）
- $y$：leSAX tree 中的位置
- $f_l(\cdot)$：learned index model

Where Used: Section IV-C

## Formula 8: Learned Index Position Prediction

LaTeX:
$$pos = F(key) \times Num_L$$

Meaning: 通过估计 CDF 预测 leSAX representation 在树中的位置

Variables:
- $F(\cdot)$：estimated CDF，计算 $P(x \leq key)$
- $key$：查询的 leSAX representation
- $Num_L$：总叶节点数

Where Used: Section IV-C

## Formula 9: Cost Model

LaTeX:
$$T_{leSAX} = \sum_{q_i} \left[T_{learned}(q_i) + \delta_{q_i} T_{tree}(q_i) + T_{retrieve}(q_i)\right] = a + bX + c\frac{M}{2^X}$$

Meaning: leSAX index 总查询时间成本模型

Variables:
- $T_{learned}$：learned index 部分（常数）
- $T_{tree}$：tree 部分（依赖 $X$）
- $T_{retrieve}$：raw time series retrieval（依赖 $X$ 和 $M$）
- $\delta_{q_i} = 0$ if learned index predicts correctly, else $1$
- $a, b, c$：数据集相关常数
- $X \in [S, S \cdot B]$：leaf number factor

Where Used: Section IV-E

## Formula 10: leSAX Order

LaTeX:
$$F(\text{leSAX}_i) = b_i^1(1) b_i^2(1) \cdots b_i^S(1) \cdots b_i^1(B) \cdots b_i^S(B)$$

Meaning: leSAX 表示的排序函数——按列优先（先取各 subsequence 的第 1 个 bit，再取第 2 个 bit...）

Variables:
- $b_i^s(k)$：第 $i$ 个序列第 $s$ 个子序列的第 $k$ 个 bit

Where Used: Section IV-A, Definition 1

---

# Pseudocode

**Memory State 定义：** 算法执行过程中需要长期保持的持久化状态变量（如缓冲区、哈希表、游标等）。

**统一状态空间（六篇论文通用）：**
- **IDLE / READY / BUILDING / BUFFERING / PROCESSING / UPDATING / DONE / ERROR**

## Algorithm 2: INITLTREE - leSAX Tree Initialization

Purpose: 初始化 leSAX tree，为所有时间序列生成 leSAX 表示并按 order 分配到叶节点

Input: $\mathcal{D} = \mathbb{T}_{M \times N}$, SAXnet, $S$, $B$, $X$

Output: LTREE

Memory State:
| 持久化状态变量 | 类型 | 状态 |
|---|---|---|
| LTREE：leSAX tree | Tree | BUILDING → DONE |
| $\Phi_i$：叶节点原始序列集 | Set[Series] | BUFFERING → READY |
| SAXnet：已训练 SAXnet | NeuralNetwork | READY |

Procedure:
```
Initialize LTREE with S, B, X
Initialize time series set Phi_i = empty for LTREE.v_i, i in [0, 2^X - 1]
for m := 0; m < M; m++ do
    leSAX_m := SAXnet(T_m, S, B)
    locate the v_i of leSAX_m from LTREE
    Phi_i.add(T_m)
// Bulk loading
for i := 0; i < 2^X; i++ do
    LTREE.v_i.add(Phi_i)
return LTREE
```

Time Complexity: $O(2^{S \cdot B}) + O(M \cdot f(S \cdot B)) + O(M)$

Space Complexity: $O(M \cdot N + 2^X)$

## Algorithm 3: REDISTLTREE - leSAX Tree Redistribution

Purpose: 对初始 LTREE 进行 split/merge 以达到 near-uniform distribution

Input: LTREE

Output: Optimal leSAX tree $LTREE^*$

Memory State:
| 持久化状态变量 | 类型 | 状态 |
|---|---|---|
| $Q$：FIFO candidate queue | Queue[Node] | PROCESSING → DONE |
| $LTREE^*$：最优树 | Tree | UPDATING → DONE |

Procedure:
```
Initialize Q := all 2^X leaf nodes
LTREE* := LTREE
while Q != empty do
    v := Q.dequeue()
    if CANSPLIT(v) then
        LTREE*, Q := SPLITLEAF(LTREE*, v, Q)
    else if CANMERGE(v) then
        LTREE*, Q := MERGELEAF(LTREE*, v, Q)
    else
        continue
return LTREE*
```

Time Complexity: $O(Y \cdot |\Phi_p| + Z \cdot |C|)$, $Y+Z \leq 2^X$

Space Complexity: 同 LTREE

## Algorithm 6: Exact KNN Query on leSAX Index

Purpose: 使用 leSAX index 执行精确 KNN 查询

Input: $q$, $K$, LTREE, SAXnet, $S$, $B$

Output: $\mathcal{P}$：exact top-K nearest neighbors

Memory State:
| 持久化状态变量 | 类型 | 状态 |
|---|---|---|
| $Q$：候选优先队列 | PriorityQueue | PROCESSING → DONE |
| $\mathcal{P}$：精确结果列表 | List[(Series, distance)] | PROCESSING → DONE |

Procedure:
```
Initialize Q as priority queue with max size K
leSAX_i := SAXnet(q, S, B)
if LEARNED_INDEX(leSAX_i) is available then
    Q := LEARNED_INDEX.predict(leSAX_i)
else
    Q := LTREE.search(leSAX_i)
Initialize exact := false
while Q.size < K or not exact do
    if i < 2^{S*B} - 1 then
        Q.add(LTREE.search(leSAX_{i+1}))
    if i > 0 then
        Q.add(LTREE.search(leSAX_{i-1}))
    if Q.maxDist < getMinDist(child node) then
        exact := true
Initialize P as empty list
for each candidate in Q do
    d := dist(candidate, q)
    P.add(d)
Sort P by distance
P := P[0:K]
return P
```

Time Complexity: $O(\log 2^{S \cdot B} + \frac{M}{2^{S \cdot B}})$

Space Complexity: $O(K)$

---

# Experimental Setup

Hardware:
- CPU (Training): Xeon Gold 6226 CPU @ 2.70GHz
- GPU (Training): NVIDIA Tesla A100, 80GB memory
- CPU (Indexing/Query): AMD EPYC 7742 CPU @ 2.25GHz, 1TB RAM, 256MB L3 cache, 1152GB SWAP
- Disk: 1.8TB HDD
- Network: Not mentioned in paper

Software:
- Operating System (Training): Oracle Linux 8.6 (64-bit)
- Operating System (Indexing/Query): Oracle Linux 8.8 (64-bit)
- Compiler: GCC 12.2
- Programming Language: Not explicitly mentioned（PyTorch for SAXnet; C++ for index based on GCC）
- Library: PyTorch

Parameters:

| 参数名称 | 默认值 | 参数含义 |
|---|---|---|
| Subsequence number $S$ | 4 | leSAX representation 的子序列数 |
| Bits per subsequence $B$ | 4 | 每子序列 bit 数 |
| leSAX representation length | $S \times B = 16$ | 总 bits 数 |
| Batch size | 1024 | SAXnet 训练 batch size |
| Channels | 256 | 卷积通道数 |
| Kernel size | 3 | 卷积核大小 |
| Learning rate | $10^{-5}$ to $10^{-2}$（动态调整） | 训练学习率范围 |
| Training epochs | 100 | SAXnet 训练轮数 |
| $\alpha$ | 1 | LAE loss 平衡超参数 |
| $\beta$ | 0.01 | LSAX entropy loss 权重 |
| $\gamma$ | 0.5 | LSAX quantization loss 权重 |
| Leaf fill factor $X$ | $\approx 16$（cost model 确定） | 叶节点数量因子 |
| 3-σ rule | $\mu \pm 3\sigma$ | Split/merge 条件 |
| Dataset sizes (Synthetic) | 50GB–500GB (50M–500M instances) | 可扩展性测试 |
| Time series lengths | 16, 32, 64, 128, 256, 512, 1024 | 可扩展性测试 |

Parameter Tuning Range: $X$ 通过 cost model $T_{leSAX} = a + bX + cM/2^X$ 最优求解；learning rate 动态调整 $10^{-5}$–$10^{-2}$

Random Seed: Not mentioned in paper

Run Count: 5 次重复实验，报告均值

Warm-up Count: Not mentioned in paper

Evaluation Protocol:
- 100 次 1NN 查询连续执行（sequential mode）
- 每次实验重复 5 次，报告均值
- 标准差因变化极小被省略

---

# Dataset Characteristics

## Dataset 1: Seismic
- Dataset Name: Seismic [28, 42]
- Source: Real（全球地震波记录）
- Real or Synthetic: Real
- Number of Records: 100M
- Time Span: Not mentioned in paper
- Sampling Rate: Not mentioned in paper
- Dimensions: 256
- Data Type: Real-valued, z-normalized
- Missing Values: Not mentioned in paper
- Noise Characteristics: Not mentioned in paper
- Train/Test Split: Queries as in [28]
- Download Information Mentioned in Paper: Not mentioned in paper

## Dataset 2: Astronomy
- Dataset Name: Astronomy [4, 38]
- Source: Real（天体观测数据）
- Real or Synthetic: Real
- Number of Records: 270M
- Time Span: Not mentioned in paper
- Sampling Rate: Not mentioned in paper
- Dimensions: 256
- Data Type: Real-valued, z-normalized
- Missing Values: Not mentioned in paper
- Noise Characteristics: Not mentioned in paper
- Train/Test Split: Queries as in [28]
- Download Information Mentioned in Paper: Not mentioned in paper

## Dataset 3: Syn-wz (Synthetic with z-normalization)
- Dataset Name: Syn-wz
- Source: Random walk generator
- Real or Synthetic: Synthetic
- Number of Records: 50M–500M
- Time Span: Not applicable
- Sampling Rate: Not applicable
- Dimensions: 96, 128, 256 (default 256)
- Data Type: Real-valued, z-normalized
- Missing Values: No
- Noise Characteristics: Random walk生成
- Train/Test Split: Not mentioned in paper
- Download Information Mentioned in Paper: Not mentioned in paper

## Dataset 4: Syn-woz (Synthetic without z-normalization)
- Dataset Name: Syn-woz
- Source: Random walk generator
- Real or Synthetic: Synthetic
- Number of Records: 50M–500M
- Time Span: Not applicable
- Sampling Rate: Not applicable
- Dimensions: 96, 128, 256 (default 256)
- Data Type: Real-valued, not z-normalized
- Missing Values: No
- Noise Characteristics: Random walk生成
- Train/Test Split: Not mentioned in paper
- Download Information Mentioned in Paper: Not mentioned in paper

---

# Parameter Sensitivity

Most Sensitive Parameter: Leaf fill factor $X$

Reason: $X$ 直接决定叶节点数量 $2^X$，影响树深度、检索时间和 learned index 的 CDF 拟合难度。$X$ 过小导致叶节点过大（检索慢），$X$ 过大导致树深度增加（遍历慢）。

Sensitivity Experiment: Not explicitly as parameter sweep（通过 cost model $T_{leSAX} = a + bX + cM/2^X$ 分析求解最优 $X$）

Key Observation: Empirical results confirm cost model selects optimal $X \approx 16$，matching best heuristic choices

---

# Evaluation Metrics

## Metric 1: Query Time
- Formula: 100 次 1NN 查询的总时间或平均时间（seconds）
- Meaning: 查询效率度量，越低越好
- Optimization Goal: Minimize

## Metric 2: Speedup Ratio
- Formula: $\frac{\text{baseline query time}}{\text{leSAX query time}}$
- Meaning: 相对基线的加速比
- Optimization Goal: Maximize (>1)

## Metric 3: Learned Index Accuracy
- Formula: $\frac{\text{correct predictions}}{\text{total predictions}}$
- Meaning: learned index 正确预测位置的百分比
- Optimization Goal: Maximize

---

# Baselines

## Baseline 1: iSAX-PAA (MESSI)
- Name: iSAX-PAA (iSAX representation based on PAA + MESSI)
- Reference Paper: [28] for MESSI, [8] for PAA, [18] for SAX
- Core Idea: 使用 PAA + SAX 手工技术生成 iSAX 表示 + MESSI 索引
- Advantages: SOTA iSAX-based 方法
- Disadvantages: 仅支持 z-normalized 数据；表示空间利用率不足 50%
- Why Chosen: 最主流的 iSAX 基线

## Baseline 2: iSAX-DEA (MESSI)
- Name: iSAX-DEA (iSAX representation based on DEA + MESSI)
- Reference Paper: [42] for DEA
- Core Idea: 使用 deep embedding approximation (DEA) 替代 PAA 生成 iSAX 表示 + MESSI
- Advantages: 学习到的表示优于 PAA
- Disadvantages: 仍受 z-normalization 和 SAX 符号化限制
- Why Chosen: 代表最新 iSAX 改进

## Baseline 3: DSTree
- Name: DSTree
- Reference Paper: [43]
- Core Idea: 动态自适应分段 + EAPCA 表示的树形索引
- Advantages: 空间和时间效率好
- Disadvantages: 仍使用手工技术
- Why Chosen: 代表非 iSAX 树形索引基线

## Baseline 4: FAISS-CPU
- Name: FAISS-CPU
- Reference Paper: [7]
- Core Idea: Facebook AI Similarity Search（CPU 版本）——高性能向量相似性搜索库
- Advantages: 工业级实现
- Disadvantages: 非专门为时序设计
- Why Chosen: 通用向量搜索基线

## Baseline 5: FAISS-GPU
- Name: FAISS-GPU
- Reference Paper: [7]
- Core Idea: FAISS GPU 加速版本
- Advantages: 硬件加速，极低延迟
- Disadvantages: 需要 GPU
- Why Chosen: 硬件加速上界参考

---

# Innovation Extraction

Existing Limitation:
iSAX-based 索引依赖手工设计的近似技术（PAA、SAX），导致：(1) 仅捕获子序列内局部信息；(2) z-normalization 使 iSAX 表示空间 50%+ 不可用（Theorem 2: $Pr = 2^{1-S}$）；(3) 查询效率变化大，叶节点分布不均匀。learned index 尚未应用于时序相似性搜索。

Innovation:
1. SAXnet——首个学习 SAX 表示的两阶段神经网络：Stage 1 autoencoder 保持形状和相似性；Stage 2 hashing network 学习充分利用表示空间的 leSAX representation（不受 z-normalization 限制）
2. leSAX order——按列优先排列多子序列二进制位，建立有序键空间
3. leSAX index spillover 结构——learned index + leSAX tree 双重保障：learned index 预测成功绕过树（95.6% 准确率），失败时 fallback 到树
4. REDISTLTREE——基于 3σ-rule 的 split/merge 重分布算法，使叶节点近均匀分布，CDF 近似线性
5. Cost model——分析最优 leaf fill factor $X$

Technical Effect:
- leSAX 比 iSAX-PAA 快 5.3x–17.2x
- 比 iSAX-DEA 快 4.2x–6.8x
- 比 DSTree 快 3.6x–4.8x
- 支持 non-z-normalized 数据（iSAX-PAA 完全失败）
- learned index only 准确率 95.6%，spillover 结构解决剩余 4.4%
- 2 层 leSAX index 叶节点最多仅 2000 条原始序列（100M 数据集中仅 0.002%）

Applicable Scenario:
- 大规模时序数据（最多 500M 条，500GB）的相似性搜索
- 支持 z-normalized 和 non-z-normalized 数据
- 离线训练 + 高效在线查询的索引场景

Potential Patent Keywords:
- Learned SAX Representation / 学习型 SAX 表示
- SAXnet Two-stage Neural Network / 两阶段 SAX 学习网络
- leSAX Index Spillover Structure / 溢出结构索引
- leSAX Tree Redistribution / 树重分布算法
- Full Representation Space Utilization / 全表示空间利用
- leSAX Order / leSAX 排序

---

# Implementation Hints

Core Modules:
1. SAXnet：两阶段神经网络（autoencoder + hashing network）
2. leSAX Tree：树初始化 + 重分布
3. Learned Index Model：CDF 拟合 + 位置预测
4. Query Engine：spillover 搜索 + KNN 扩展

External Dependencies: PyTorch

Implementation Notes:
- Inner product 高效计算：$f_{he}(\hat{T}_i) \cdot f_{he}(\hat{T}_{i-1}) = S \cdot B - 2\|f_{he}(\hat{T}_i) - f_{he}(\hat{T}_{i-1})\|_1$
- leSAX order 采用列优先排列（先各子序列第1个bit，再各子序列第2个bit...）
- 实际索引中 -1 转换为 0

Known Difficulties:
- SAXnet 两阶段训练需要仔细调参（$\alpha, \beta, \gamma, \lambda$）
- REDISTLTREE 可能对初始分布敏感
- Learned index 的 4.4% 错误率需 spillover 结构处理
- 非 z-normalized 数据的 SAXnet 训练可能比 z-normalized 更复杂

Edge Cases:
- Non-z-normalized 数据：iSAX-PAA 不支持，leSAX 正常工作
- 大 $K$ 值 KNN：$K$ 从 1→2 查询时间急剧增加，之后趋于平缓
- 长序列（>512）：leSAX 性能优势更显著（3.0x–5.8x at length 1024）

Memory Considerations:
- leSAX representation: 2 bytes/series（$S=4, B=4 \rightarrow 16$ bits）
- 100M 序列仅需 200MB leSAX 存储
- 2 层 leSAX index 叶节点最多 2000 条原始序列

---

# Mapping to C++ Components

Suggested Classes:
- `SAXnet`：两阶段神经网络封装
- `LeSAXIndex`：leSAX index 主类（spillover 结构）
- `LeSAXTree`：leSAX tree（INIT + REDIST）
- `LearnedIndexModel`：CDF 拟合模型
- `KNNQueryEngine`：KNN 查询引擎
- `CostModel`：成本模型

Suggested Structs:
- `LeSAXRepr`：$\{bits[S \cdot B]\}$ leSAX 表示
- `TreeNode`：$\{prefix, children, raw_series\}$ 树节点
- `Candidate`：$\{series, distance\}$ 候选

Suggested Enums:
- Not explicitly needed

Suggested Interfaces:
- `ITimeSeriesEncoder`：编码器接口
- `IIndex`：索引接口

Suggested Modules:
- `saxnet`：SAXnet 训练模块
- `lesax_tree`：leSAX tree 模块
- `learned_index`：learned index 模块
- `query`：查询模块

---

# Reproduction Difficulty

Difficulty: Medium

Reason: SAXnet 两阶段网络训练需要 PyTorch 专业知识和调参；leSAX index 构建逻辑相对清晰但需要处理大量序列；成本模型验证可能较繁琐

Main Bottlenecks:
- SAXnet 两阶段训练的收敛和调参（$\alpha, \beta, \gamma$）
- SAXnet 架构细节（Stacked Dilated ResBlocks 等）
- leSAX tree REDIST 的正确性和效率
- 大规模数据集（500GB）上的索引构建效率

Missing Details in Paper:
- SAXnet 的完整网络架构（LayerNorm, Conv, MaxPool, Linear, Tanh, LeakyReLU, Stacked Dilated ResBlocks 的具体配置）
- 随机种子
- 训练/测试 query 划分方式
- FAISS 的具体配置参数
- 预热轮数
- 操作系统版本（仅提及 Linux 版本）

---

# One Sentence Summary

leSAX 是首个将 learned index 应用于时序相似性搜索的方法，通过 SAXnet 学习充分利用表示空间的 leSAX representation，结合 spillover 结构（learned index + redistribution tree）实现比 iSAX-based 方法快 3.6x–17x 的查询加速。

---

# Extraction Quality Checklist

- [x] 所有公式已提取（10 formulas）
- [x] 所有算法已提取（Algorithm 2, 3, 4, 5, 6）
- [x] 所有数据结构已提取（5 data structures）
- [x] 所有实验参数已提取
- [x] 所有 Baseline 已提取（5 baselines）
- [x] 所有评价指标已提取（3 metrics）
- [x] 所有时序特征已提取
- [x] 所有索引结构已提取
- [x] 未使用论文外推测
