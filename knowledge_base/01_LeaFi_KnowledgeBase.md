# Paper Metadata

Title: LeaFi: Data Series Indexes on Steroids with Learned Filters

Authors: Qitong Wang, Ioana Ileana, Themis Palpanas

Year: 2025

Venue / Journal / Conference: Proceedings of the ACM on Management of Data (PACMMOD), Volume 3, Issue 1 (SIGMOD 2025)

DOI (if available): https://doi.org/10.1145/3709701

Keywords: Data Series, Similarity Search, Index, Machine Learning

---

# Problem Definition

论文解决什么问题？
- 树形数据序列索引在相似性搜索中存在显著的剪枝效率低下问题，大量时间浪费在验证是否还有更优结果上（nearest neighbor已找到但搜索仍需很长时间才终止）。

输入是什么？
- 查询序列 $S_q$；数据序列集合 $\mathcal{S} = \{S_1, ..., S_n\}$；用户定义的结果质量目标 $Q$（如 99% recall）；最近邻数量 $k$。

输出是什么？
- 搜索结果的 top-k 最近邻序列集合 $\mathcal{S}_r$。

目标优化什么指标？
- 搜索时间（query time，越低越好）；剪枝率（pruning ratio，越高越好）；同时维持目标 recall（如 99%）。

约束条件是什么？
- GPU 显存容量 $c_M$ 限制可插入的 learned filter 数量；用户指定的结果质量目标 $Q$。

论文假设了哪些前提？
- 树形索引已将相似序列分组到相同叶节点（leaf node clustering assumption）；现有树形索引（如 DSTree、MESSI/iSAX）的叶节点 summarization 提供的 lower bound 不够紧致；Learned filter（MLP）推理时间远小于叶节点全扫描时间时才有益。

---

# Core Idea

在树形序列索引的叶节点上插入机器学习模型（Learned Filters / LeaFi），预测叶节点的 node-wise nearest neighbor distance 作为更紧致的距离下界用于剪枝决策，配合 conformal auto-tuner 在查询时动态调整预测值以支持用户指定的召回率目标。

---

# Data Structure

## DS1: Data Series

Name: Data Series / $S$

Purpose: 时间序列的基本表示单元

Stored Fields:
- $p_i = (v_i, t_i)$：点，其中 $v_i$ 为实数值，$t_i$ 为位置索引
- $m$：序列长度
- 原始序列值（存储在叶节点中）
- Summarization $E = \{e_1, ..., e_l\}$：低维表示（如 SAX 或 APCA）

Relationships with Other Structures: 存储在 Leaf Node 中；Summarization 用于计算距离下界

Update Mechanism: Not mentioned in paper (论文聚焦于静态数据集上的搜索)

Memory Characteristics: 每条序列存储 $m$ 个点

## DS2: Tree-based Index ($I$)

Name: Tree-based Series Index (如 DSTree, MESSI/iSAX)

Purpose: 加速数据序列相似性搜索

Stored Fields:
- Internal Nodes $I_i$：包含 node summarization $E_{N_i}$，用于路由
- Leaf Nodes $L_i$：存储原始序列
- Node Summarization $E_{N_i}$：聚合该节点中所有序列的 summarizations
- 叶节点分裂阈值（split threshold，论文设为 10k）

Relationships with Other Structures: Internal node 路由序列到子节点；Leaf node 存储原始序列

Update Mechanism: Not mentioned in paper

Memory Characteristics: 叶节点数量可达 100K 级别

## DS3: Learned Filter ($M_i$)

Name: Learned Filter / $M_i$

Purpose: 预测叶节点 $L_i$ 的 node-wise nearest neighbor distance $d_L$，作为更紧致的剪枝下界

Stored Fields:
- MLP 模型权重（默认 1 隐藏层，隐藏层维度与输入序列维度相同）
- 对应的 conformal auto-tuner $f_c^i$

Relationships with Other Structures: 每个 filter $M_i$ 绑定到特定叶节点 $L_i$；auto-tuner $f_c^i$ 绑定到 filter $M_i$

Update Mechanism: 在索引构建阶段训练；增量学习（incremental learning）作为未来工作提及

Memory Characteristics:
- 单个 filter 的 GPU 显存占用 $w$（所有 filter 使用相同架构时 $w_i = w$）
- 额外空间开销 < 5% 数据大小（在 Seismic 100M 数据集上 DSTree 为 4.7 GB，MESSI 为 4.8 GB）

## DS4: Conformal Auto-tuner ($f_c^i$)

Name: Conformal Auto-tuner / $f_c^i$

Purpose: 建立搜索质量 $q$ 与预测调整偏移量 $o$ 之间的映射 $f_c: q \rightarrow o$，支持查询时用户指定质量目标

Stored Fields: Spline regression model 参数

Relationships with Other Structures: 每个 learned filter $M_i$ 绑定一个 auto-tuner $f_c^i$

Update Mechanism: 在索引构建阶段使用 calibration set 拟合

Memory Characteristics: Not mentioned in paper

## DS5: Priority Queue (搜索结果)

Name: Priority Queue / $\mathcal{S}_r$

Purpose: 维护 best-so-far 的 top-k 最近邻结果

Stored Fields: 最多 $k$ 个 $(S_c, d(S_q, S_c))$ 对

Relationships with Other Structures: 在搜索过程中动态更新

Update Mechanism: 发现更近邻居时更新

Memory Characteristics: 大小为 $k$ 的优先队列

## DS6: Hash Table (查询缓存)

Name: Hash Table (quality target cache)

Purpose: 避免对相同质量目标 $Q$ 重复计算 auto-tuning

Stored Fields: $(Q, \{o_i\})$ 映射

Relationships with Other Structures: 与 conformal auto-tuner 配合使用

Update Mechanism: 首次遇到某 $Q$ 时计算并缓存

Memory Characteristics: Not mentioned in paper

---

# Compression Algorithm

Not mentioned in paper（LeaFi 本身不是压缩算法，而是索引增强框架）

---

# Algorithm Variants

Not mentioned in paper（LeaFi 是一个统一框架，未在论文中定义不同变体版本；但通过改变 filter 模型类型（MLP/CNN/RNN）可产生不同实例）

---

# Time-Series Specific Features

Error Bound Type: None（LeaFi 不进行压缩，不产生重构误差）

Error Bound Formula: Not applicable

Streaming Support: Not Supported

Streaming Mechanism: Not mentioned in paper

Window Size: Not applicable

Batch Size: Not applicable

Segment Granularity: Not applicable

Lossless or Lossy: Not applicable（LeaFi 是索引增强，不影响数据完整性）

Out-of-Order Data Support: Not Supported（论文假设静态数据集）

Handling Strategy: Not mentioned in paper

Online Update Support: Not Supported（作为 future work 提及 incremental learning 可能性）

Concept Drift Handling: Not Supported

Missing Value Handling: Not mentioned in paper

---

# Query Algorithm

## Query 1: LeaFi-enhanced Similarity Search

Algorithm Name: LeaFi-enhanced Search (Algorithm 2)

Input:
- 查询序列 $S_q$
- LeaFi-enhanced 索引 $I_F$
- 结果质量目标 $Q$
- 最近邻数量 $k$

Output: 搜索结果 $\mathcal{S}_r$

Workflow:
1. Auto-tune learned filters：`$I_F$ = AutoTuneFilters($I_F$, $Q$)` — 根据质量目标 $Q$ 调整每个 filter 的预测偏移量
2. 初始化 `$d_{bsf}$ = INF`，`$\mathcal{S}_r$ = PriorityQueue($\emptyset$, $k$)`
3. 按索引 $I_F$ 建议的顺序遍历叶节点 $N_i$：
   a. 若 `$d_{lb} > d_{bsf}$`，则 prune（summarization-based pruning）
   b. 若 $N_i$ 中有 filter $M_i$ 且 `$d_F > d_{bsf}$`，则 prune（filter-based pruning）
   c. 否则，搜索 $N_i$：$\mathcal{S}_{r,i}, d_L = \text{SearchNode}(N_i, d_{bsf})$
   d. 若 $d_L \leq d_{bsf}$，更新 $d_{bsf} = d_L$，$\mathcal{S}_r = \mathcal{S}_r \oplus \mathcal{S}_{r,i}$
4. 返回 $\mathcal{S}_r$

Time Complexity: 叶节点遍历 + filter 推理开销；filter 推理开销被剪枝率提升所覆盖

Space Complexity: $O(k)$ 优先队列 + hash table 缓存

## Query 2: Auto-tuning Procedure (查询前预处理)

Algorithm Name: AutoTuneFilters

Input: LeaFi-enhanced index $I_F$，质量目标 $Q$

Output: auto-tuned 的 filter 预测下界

Workflow: 对每个 learned filter $M_i$，通过 $f_c^i(Q)$ 获取偏移量 $o_i$，计算调整后的下界 $d_F^i = d_f^i - o_i$

Time Complexity: $O(n_F)$，其中 $n_F$ 为 filter 数量

Space Complexity: Hash table 缓存，首次计算后复用

---

# Query Capability Matrix

Point Query: Supported（通过 Euclidean distance 或 DTW 的最近邻搜索）

Range Query: Not mentioned in paper

Aggregation Query: Not mentioned in paper

Similarity Search: Supported（k-NN similarity search，主打的查询类型）

Whole Sequence Matching: Supported（基于 Euclidean distance / DTW 的全序列匹配）

Subsequence Matching: Not mentioned in paper

kNN Query: Supported（核心支持类型，k 可配置）

Top-k Query: Supported（显式支持 k 个最近邻）

Online Query: Not mentioned in paper

Streaming Query: Not Supported

Average Complexity: 取决于剪枝效率，论文报告最高 32x 加速

Worst-case Complexity: 等同原始索引搜索（不剪枝任何叶节点，即 $d_F \leq d_{bsf}$ 始终成立）

---

# Index Structure

Index Name: LeaFi-enhanced Tree-based Index ($I_F$)

Purpose: 在传统树形序列索引上增加 learned filters，提升搜索剪枝效率

Node Structure:
- Internal Node $I_i$: 包含 node summarization $E_{N_i}$
- Leaf Node $L_i$: 包含原始序列 + 可选的 learned filter $M_i$ + 可选的 conformal auto-tuner $f_c^i$
- Node Summarization: SAX (MESSI) 或 EAPCA (DSTree)

Stored Metadata:
- Filter 选中的叶节点集合 $\{N_i^F\}$
- 每个 filter 的 MLP 权重
- 每个 filter 的 conformal auto-tuner（spline regression model）
- 叶节点大小阈值 $th$

Insertion Procedure:
1. 构建原始树形索引 $I$
2. 选择叶节点子集插入 filter（Algorithm 3）
3. 生成训练数据（index-wise + node-wise）（Algorithm 1 lines 2-8）
4. 训练 filters（Algorithm 1 line 9）
5. 拟合 conformal auto-tuners（Algorithm 1 line 10, Algorithm 4）

Deletion Procedure: Not mentioned in paper

Update Procedure: Not mentioned in paper（future work 中提及可在节点分裂时使用 incremental learning 基于父节点 filter 训练子节点 filter）

Search Procedure: 见 Query Algorithm 中的 LeaFi-enhanced Search（Algorithm 2）

Complexity Analysis:
- Index building 额外时间：$O(n_q n + t_F n_F)$
- Index building 额外空间：$O(n_q + s_F n_F)$
- Search 开销被剪枝改善覆盖

Memory Layout: 原始数据 + 索引结构 + filter 模型参数（< 5% 数据大小）

---

# Mathematical Formulas

## Formula 1 (Equation 1): Knapsack Formalization for Leaf Node Selection

LaTeX:
$$\max \sum_i b_i x_i \quad \text{s.t.} \quad \sum_i w_i x_i \leq c_M, \quad x_i \in \{0,1\}, \forall i = 1,...,n_N$$

Meaning: 将叶节点选择形式化为 0/1 背包问题，在 GPU 显存约束 $c_M$ 下选择能使搜索时间减少最多的叶节点子集

Variables:
- $b_i$：在叶节点 $N_i$ 插入 filter $M_i$ 后的期望搜索时间减少量
- $w_i$：filter $M_i$ 的 GPU 显存占用（所有 filter 同架构时 $w_i = w$）
- $x_i$：二元决策变量，$x_i = 1$ 表示在 $N_i$ 插入 filter
- $c_M$：可用 GPU 显存容量
- $n_N$：叶节点总数

Where Used: Section 4.2.1，叶节点选择

## Formula 2 (Equation 2): Expected Time Reduction $b_i$

LaTeX:
$$b_i = (1 - p_i^{lb}) \times (p_i^F \times t_S \times |N_i| - t_F)$$

Meaning: 计算在叶节点 $N_i$ 插入 filter 后的期望搜索时间减少量

Variables:
- $p_i^{lb}$：summarization-based 剪枝概率（仅用原始 summarization 下界能剪枝的概率）
- $p_i^F$：filter-based 剪枝概率（learned filter 能剪枝的概率）
- $t_S$：单条序列的距离计算时间
- $|N_i|$：叶节点 $N_i$ 包含的序列数
- $t_F$：filter 推理时间

Where Used: Section 4.2.1，叶节点选择

## Formula 3 (Equation 3): Greedy Simplification Assumption

LaTeX:
$$p_i^{lb} = p^{lb}, \quad p_i^F = p^F, \quad \forall i = 1,...,n_N$$

Meaning: 贪心简化假设——所有叶节点的 summarization-based 剪枝概率和 filter-based 剪枝概率分别相同

Variables:
- $p^{lb}$：统一剪枝概率（summarization-based）
- $p^F$：统一剪枝概率（filter-based）

Where Used: Section 4.2.2，贪心简化

## Formula 4 (Equation 4): Node Size Threshold

LaTeX:
$$th = a \cdot \frac{t_F}{t_S}$$

Meaning: 叶节点大小阈值——只有大小超过 $th$ 的叶节点才值得插入 learned filter（否则直接扫描更快）

Variables:
- $a \coloneqq 1/p^F$：超参数，filter-based 剪枝概率的倒数，直观含义为 $p^F$ 的下界
- $t_F$：filter 推理时间
- $t_S$：单条序列距离计算时间
- 论文设定 $a = 2$（即 $p^F = 50\%$）

Where Used: Section 4.2.2, Algorithm 3

## Formula 5: Node-wise Nearest Neighbor Distance

LaTeX:
$$d_L(S_q, L_i) = \min_k d(S_q, S_k), \quad S_k \in L_i$$

Meaning: 叶节点 $L_i$ 中所有序列到查询 $S_q$ 的最小距离

Variables:
- $d_L(S_q, L_i)$：叶节点 $L_i$ 的 node-wise nearest neighbor distance
- $d(\cdot, \cdot)$：距离度量（Euclidean distance 或 DTW）
- $S_k$：叶节点 $L_i$ 中第 $k$ 条序列

Where Used: Section 3, 4.1

## Formula 6: Best-so-far Distance

LaTeX:
$$d_{bsf}(S_q, N_i)$$

Meaning: 访问节点 $N_i$ 之前已知的最小距离（best-so-far result）

Variables:
- $d_{bsf}$：当前 best-so-far 距离

Where Used: Section 3, 4.1

## Formula 7: Node Summarization-based Lower Bound

LaTeX:
$$d_{lb}(S_q, N_i)$$

Meaning: 基于节点 summarization 计算的距离下界（查询 $S_q$ 与节点 $N_i$ 中所有序列的最小可能距离的下界）

Variables:
- $d_{lb}$：summarization-based lower bound

Where Used: Section 3, 4.1

## Formula 8: Filter Prediction

LaTeX:
$$d_f(S_q, M_i)$$

Meaning: learned filter $M_i$ 对查询 $S_q$ 在叶节点 $L_i$ 的 node-wise nearest neighbor distance 的原始预测

Variables:
- $d_f$：filter 原始预测值

Where Used: Section 4

## Formula 9: Conformal Adjusted Prediction (Filter-based Lower Bound)

LaTeX:
$$d_F(S_q, M_i) = d_f(S_q, M_i) - o_i$$

Meaning: 经过 conformal auto-tuner 调整后的 filter 预测下界（用于剪枝决策）

Variables:
- $d_F$：调整后的 filter-based lower bound
- $o_i = f_c^i(Q)$：由质量目标 $Q$ 决定的调整偏移量

Where Used: Section 4, 4.4

## Formula 10: Non-conformity Score (Absolute Prediction Error)

LaTeX:
$$\alpha_i \coloneqq |y_{m+i} - \hat{y}_{m+i}|, \quad i = 1, 2, ..., l - m$$

Meaning: 在 calibration set 上计算的 non-conformity score（绝对预测误差），作为候选调节偏移量

Variables:
- $\alpha_i$：第 $i$ 个校准样本的绝对预测误差
- $y_{m+i}$：第 $i$ 个校准样本的真实 node-wise nearest neighbor distance
- $\hat{y}_{m+i}$：第 $i$ 个校准样本的 filter 预测值
- $l$：总训练样本数
- $m$：proper training set 大小

Where Used: Section 3, 4.4

## Formula 11: Conformal Regression Predictive Region

LaTeX:
$$(\hat{y}_{l+1} - \alpha_{(s)}, \hat{y}_{l+1} + \alpha_{(s)})$$

Meaning: inductive conformal regression 对置信水平 $1-\delta$ 的预测区间

Variables:
- $\hat{y}_{l+1}$：新样本 $x_{l+1}$ 的预测
- $\alpha_{(s)}$：排序后的第 $s$ 个 non-conformity score
- $j_s = |\{\alpha_i : \alpha_i \geq \alpha_{(s)}\}|$，满足 $\delta = j_s / (l - m + 1)$

Where Used: Section 3

## Formula 12: Conformal Auto-tuner Mapping

LaTeX:
$$f_c^i : q \rightarrow o$$

Meaning: 将搜索质量目标 $q$ 映射到 filter $M_i$ 的预测调整偏移量 $o$ 的 learned mapping

Variables:
- $f_c^i$：filter $M_i$ 的 conformal auto-tuner（spline regression）
- $q$：搜索质量目标（如 recall target）
- $o$：预测调整偏移量

Where Used: Section 4.4

---

# Pseudocode

**Memory State 定义：** 算法执行过程中需要长期保持的持久化状态变量（如缓冲区、哈希表、游标等）。

**统一状态空间定义（六篇论文通用）：**
- **IDLE**：未初始化状态
- **READY**：已初始化/已加载，等待数据或查询
- **BUILDING**：正在构建/训练中
- **BUFFERING**：正在积累/缓存数据中
- **PROCESSING**：正在处理/计算中
- **UPDATING**：正在更新内部状态
- **DONE**：操作完成，结果就绪
- **ERROR**：异常状态

## Algorithm 1: LeaFi-enhanced Index Building

Purpose: 在原始树形索引 $I$ 上增强 learned filters 构建 LeaFi-enhanced index $I_F$

Input:
- $\mathcal{S}$：数据序列集合，size $n$
- $I$：原始树形索引
- $n_q = n_q^{(g)} + n_q^{(l)}$：训练数据大小
- $c_M$：可用 GPU 显存

Output: LeaFi-enhanced 索引 $I_F$

Memory State:
| 持久化状态变量 | 类型 | 状态 |
|---|---|---|
| $\{N_i^F\}$：选中插入 filter 的叶节点集合 | Set[Node] | BUILDING → READY |
| $\mathcal{S}_q^{(g)}$：全局训练查询集 | Set[Series] | BUILDING → READY |
| $T_g \coloneqq \{(d_{bsf}, d_L)\}$：全局训练目标集 | Set[(real, real)] | BUFFERING → READY |
| $\mathcal{S}_q^{(l)}$：局部训练查询集 | Set[Series] | BUILDING → READY |
| $T_l \coloneqq \{d_L\}$：局部训练目标集 | Set[real] | BUFFERING → READY |
| $\{M_i\}$：已插入的 learned filters | Set[MLP Model] | BUILDING → READY |
| $\{f_c^i\}$：conformal auto-tuners | Set[Spline Model] | BUILDING → READY |

Procedure:
```
{ N_i^F } := SelectLeafNode(I, c_M)
S_q^{(g)} := GenerateGlobalQueries(S)
T_g := { (d_bsf, d_L) } := SearchGlobalQueries(I, n_q^{(g)}, { N_i^F })
S_q^{(l)} := empty, T_l := empty
for each N_i^F in { N_i^F } do
    S_q^{(l),i} := GenerateLocalQueries(N_i^F, n_q^{(l)}, T_g)
    T_{l,i} := { d_L } := SearchLocalQueries(N_i^F, n_q^{(l)})
    S_q^{(l)} := S_q^{(l)} union S_q^{(l),i}
    T_l := T_l union T_{l,i}
I_f := TrainFilters({ N_i^F }, S_q^{(g)}, T_g, S_q^{(l)}, T_l)
I_F := FitAutoTuners(I_f, S_q^{(g)}, T_g)
return I_F
```

Time Complexity: $O(n_q \cdot n + t_F \cdot n_F)$（不包括原始索引构建时间）

Space Complexity: $O(n_q + s_F \cdot n_F)$（不包括数据和原始索引空间）

## Algorithm 2: LeaFi-enhanced Search

Purpose: 使用 LeaFi-enhanced 索引回答 k-NN 相似性查询

Input:
- $S_q$：查询序列
- $I_F$：LeaFi-enhanced 索引
- $Q$：结果质量目标（如 recall target）
- $k$：最近邻数量

Output: 搜索结果 $\mathcal{S}_r$

Memory State:
| 持久化状态变量 | 类型 | 状态 |
|---|---|---|
| $d_{bsf}$：best-so-far 距离 | real | PROCESSING → DONE |
| $\mathcal{S}_r$：top-k 结果优先队列 | PriorityQueue[(Series, real)] | PROCESSING → DONE |
| $o_i$（每个 filter）：调整偏移量 | real | READY |
| HashTable：质量目标缓存 | Map[Q, List[offset]] | READY（首次计算后持久化） |

Procedure:
```
I_F := AutoTuneFilters(I_F, Q)
d_bsf := INF
S_r := PriorityQueue(empty, k)
for each N_i in [N_j], ordered by I_F do
    if d_lb > d_bsf then
        continue
    if M_i in N_i and d_F > d_bsf then
        continue
    S_{r,i}, d_L := SearchNode(N_i, d_bsf)
    if d_L <= d_bsf then
        d_bsf := d_L
        S_r := S_r merge S_{r,i}
return S_r
```

Time Complexity: 取决于剪枝效率（论文报告最高 32x 加速）

Space Complexity: $O(k)$ + hash table 缓存

## Algorithm 3: Leaf Node Selection

Purpose: 选择哪些叶节点插入 learned filter 以获得最大搜索时间减少

Input:
- $\{N_i\}$：索引 $I_F$ 的所有叶节点
- $c_M$：可用 GPU 显存
- $a$：超参数（paper 设为 2）

Output: 选中插入 filter 的叶节点集合 $\mathcal{N}_r$

Memory State:
| 持久化状态变量 | 类型 | 状态 |
|---|---|---|
| $w$：单个 filter 的 GPU 显存占用 | real | READY |
| $t_F$：filter 推理时间 | real | READY |
| $t_S$：单序列距离计算时间 | real | READY |
| $th$：叶节点大小阈值 | integer | READY |
| $c_r$：剩余 GPU 显存 | real | PROCESSING → DONE |
| $\mathcal{N}_r$：选中叶节点集合 | Set[Node] | PROCESSING → DONE |

Procedure:
```
w := GetGpuMemoryFootprint(filter)
t_F := GetFilterInferenceTime()
t_S := GetSeriesDistanceCalcTime()
th := a * t_F / t_S
[ N_{(j)} ] := Sort({ N_i }, key = |N_i|, order = descending)
c_r := c_M
N_r := empty
for each N_{(j)} in [ N_{(j)} ] do
    if |N_{(j)}| > th and c_r >= w then
        N_r := N_r union { N_{(j)} }
        c_r := c_r - w
    else
        break
return N_r
```

Time Complexity: $O(n_N \log n_N)$（排序主导）

Space Complexity: $O(n_N)$

## Algorithm 4: Conformal Auto-tuner Learning

Purpose: 为每个 learned filter 学习质量目标到调整偏移量的映射

Input:
- $\{M_i\}$：已插入的 learned filters
- $\mathcal{S}_q^{(c)}$：calibration set 查询序列

Output: learned auto-tuners $\{f_c^i\}$

Memory State:
| 持久化状态变量 | 类型 | 状态 |
|---|---|---|
| $E_i$（每个 filter）：(质量, 偏移) 对集合 | Set[(real, real)] | BUFFERING → READY |
| $\{\alpha\}_i$（每个 filter）：绝对预测误差列表 | List[real] | PROCESSING → READY |
| $[\alpha]_i$（每个 filter）：排序后误差列表 | List[real] | PROCESSING → READY |
| $f_c^i$（每个 filter）：spline regression model | SplineModel | BUILDING → READY |

Procedure:
```
for each M_i in { M_i } do
    E_i := empty
    { alpha }_i := CalcAbsPredErrors(M_i, S_q^{(c)})
    [ alpha ]_i := Sort({ alpha }_i)
for each j in [1, |S_q^{(c)}|] do
    for each M_i in { M_i } do
        o_{j,i} := alpha_{i,(j)}
    for each S_q^{(c),k} in S_q^{(c)} do
        S_{r,k} := SimulateSearch(I_F, { o_i }_j, S_q^{(c),k})
        q_{j,k} := EvaluateQuality(S_{r,k})
    for each M_i in { M_i } do
        E_i := E_i append (q_{j,k}, o_{j,i})
for each M_i in { M_i } do
    f_c^i := FitSplineRegression(E_i)
return { f_c^i }
```

Time Complexity: $O(|S_q^{(c)}| \cdot n_F)$

Space Complexity: $O(|S_q^{(c)}| \cdot n_F)$

---

# Experimental Setup

Hardware:
- CPU: Intel(R) Xeon(R) Gold 6242R
- Memory: 520 GB RAM
- Disk: Not mentioned in paper
- GPU: NVIDIA Quadro RTX 6000 with 24 GB GDDR6 memory
- Network: Not mentioned in paper

Software:
- Operating System: Not mentioned in paper
- Compiler: gcc/9.4.0
- Programming Language: Not explicitly mentioned（推断为 C++ based on gcc/cuda/libtorch）
- Library: cuda/11.2, libtorch/1.13.1 (for MLP), gsl/2.7.2 (for spline regression)

Parameters:

| 参数名称 | 默认值 | 参数含义 |
|---|---|---|
| Series length | 256 (Deep: 96, SIFT: 128) | 每条序列的点数 |
| Dataset size | 25M (10M-100M 可扩展性测试) | 数据序列总数 |
| Node split threshold | 10k | 树形索引叶节点分裂的最大序列数 |
| Number of threads (MESSI) | 16 | 索引构建和查询的并行线程数 |
| Query set size | 1,000 per noise level | 每个噪声级别测试查询数 |
| Query noise levels | 10%, 20%, 30%, 40% | 查询噪声级别（高斯噪声） |
| Training data size $n_q$ | 2,000 | 训练查询总数 |
| Train/validation split | 4:1 | 训练集与验证集划分比例 |
| $n_q^{(g)} / n_q^{(l)}$ ratio | 3 | 全局训练数据与局部训练数据的比例 |
| MLP hidden layers | 1 | MLP 隐藏层数 |
| MLP hidden dimension | 同输入序列维度 | 隐藏层神经元数 |
| Optimizer | SGD | 训练优化器 |
| Max epochs | 1,000 | 最大训练 epoch 数 |
| Initial learning rate | 0.01 | 初始学习率 |
| Learning rate decay | $\div 10$ until $10^{-5}$ | 验证误差 plateau 时衰减 |
| Hyperparameter $a$ | 2 (i.e., $p^F = 50\%$) | 叶节点选择阈值系数 |
| Calibration set size | 300 validation examples | Auto-tuner 校准样本数 |
| $\epsilon$-search $\epsilon$ range | $[1, 7]$ | Grid search range |
| $\delta\epsilon$-search $\delta$ range | $[90\%, 99.9\%]$ | Grid search range |
| ProS checking nodes (DSTree) | [16, 64, 256, 512, 1024, 2048] | Early-stopping 检查点 |
| ProS checking nodes (iSAX) | [16, 64, 256, 512, 1024, 2048, 4096, 8192] | Early-stopping 检查点 |
| LT multiplier range | $[1, 20]$ | Grid search range |

Parameter Tuning Range: 搜索方法（$\epsilon$-search, $\delta\epsilon$-search, LT）使用 validation set grid search 确定最优超参数

Random Seed: Not mentioned in paper

Run Count: Not mentioned in paper

Warm-up Count: Not mentioned in paper

Evaluation Protocol:
- 每个数据集生成 4 个不同噪声级别的查询集（每个 1,000 条查询）
- 报告平均查询时间、实际 recall、剪枝率
- 质量目标默认 99% recall
- 还包括不同 recall target（95%-99.9%）、不同数据集大小（10M-100M）、不同叶节点阈值、不同 GPU 显存的扩展实验

---

# Dataset Characteristics

## Dataset 1: RandWalk
- Dataset Name: RandWalk
- Source: Synthetic [17]
- Real or Synthetic: Synthetic
- Number of Records: 25M（scale test: 10M-100M）
- Time Span: Not mentioned in paper
- Sampling Rate: Not applicable (synthetic)
- Dimensions: 256
- Data Type: Real-valued
- Missing Values: Not mentioned in paper
- Noise Characteristics: Generated by accumulating steps following standard Gaussian distribution $N(0,1)$
- Train/Test Split: Training 2,000 queries（4:1 split for train/val）；Test 4 x 1,000 queries per noise level
- Download Information Mentioned in Paper: Not mentioned in paper

## Dataset 2: Seismic
- Dataset Name: Seismic [59]
- Source: IRIS DMC (seismology)
- Real or Synthetic: Real
- Number of Records: 25M（scale test: 10M-100M）
- Time Span: Not mentioned in paper
- Sampling Rate: Not mentioned in paper
- Dimensions: 256
- Data Type: Real-valued
- Missing Values: Not mentioned in paper
- Noise Characteristics: Not mentioned in paper
- Train/Test Split: 同上
- Download Information Mentioned in Paper: Not mentioned in paper

## Dataset 3: Astro
- Dataset Name: Astro [56]
- Source: Astronomy (Hard X-rays, AGN long-term variability)
- Real or Synthetic: Real
- Number of Records: 25M（scale test: 10M-100M）
- Time Span: Not mentioned in paper
- Sampling Rate: Not mentioned in paper
- Dimensions: 256
- Data Type: Real-valued
- Missing Values: Not mentioned in paper
- Noise Characteristics: Not mentioned in paper
- Train/Test Split: 同上
- Download Information Mentioned in Paper: Not mentioned in paper

## Dataset 4: Deep
- Dataset Name: Deep [6]
- Source: Image processing (deep descriptors, billion-scale datasets)
- Real or Synthetic: Real
- Number of Records: 25M（scale test: 10M-100M）
- Time Span: Not applicable
- Sampling Rate: Not applicable
- Dimensions: 96
- Data Type: Real-valued（image descriptors, not data series）
- Missing Values: Not mentioned in paper
- Noise Characteristics: Not mentioned in paper
- Train/Test Split: 同上
- Download Information Mentioned in Paper: Not mentioned in paper

## Dataset 5: SIFT
- Dataset Name: SIFT [25]
- Source: Image processing (SIFT descriptors)
- Real or Synthetic: Real
- Number of Records: 25M（scale test: 10M-100M）
- Time Span: Not applicable
- Sampling Rate: Not applicable
- Dimensions: 128
- Data Type: Real-valued（image descriptors, not data series）
- Missing Values: Not mentioned in paper
- Noise Characteristics: Not mentioned in paper
- Train/Test Split: 同上
- Download Information Mentioned in Paper: Not mentioned in paper

---

# Parameter Sensitivity

Most Sensitive Parameter: 叶节点大小阈值 $th$（即 $a$）

Reason: 控制插入 learned filter 的叶节点数量，影响搜索时间和剪枝率。$th$ 过小导致 GPU 显存竞争增加搜索时间；$th$ 过大导致 filter 数量过少降低剪枝率。

Sensitivity Experiment: Yes（Section 5.3.3, Figure 11a-c）

Key Observation:
- 随 $th$ 增大，搜索时间先降后升，剪枝率持续下降（MESSI on Deep 25M, 40% noise）
- 无多线程 GPU 竞争时（DSTree），转折点在 $th \approx 100$
- 论文通过 $th = a \cdot t_F / t_S$ 自动确定阈值，$a=2$ 在所有实验中表现良好

---

# Evaluation Metrics

## Metric 1: Query Time
- Formula: 端到端查询执行时间（seconds）
- Meaning: 从查询发出到返回结果的时间，越低越好
- Optimization Goal: Minimize

## Metric 2: Recall-at-1
- Formula: 返回的 top-1 结果是否为真正的最近邻（$k=1$ 时）
- Meaning: 搜索准确性度量，1.0 = 完美召回
- Optimization Goal: Meet target（如 99%）

## Metric 3: Pruning Ratio
- Formula: $\frac{\text{pruned leaf nodes}}{\text{total leaf nodes}}$
- Meaning: 搜索过程中被剪枝的叶节点比例，越高表示剪枝越有效
- Optimization Goal: Maximize（同时满足 recall target）

---

# Baselines

## Baseline 1: Exact Search (Original Index)
- Name: Exact (MESSI/DSTree)
- Reference Paper: [55] for iSAX/MESSI, [65] for DSTree
- Core Idea: 使用原始树形索引进行精确 k-NN 搜索，无任何近似剪枝
- Advantages: 100% recall
- Disadvantages: 搜索时间最长
- Why Chosen: 作为精确搜索的性能上界（recall）和下界（speed）

## Baseline 2: $\epsilon$-search
- Name: $\epsilon$-search
- Reference Paper: [16]
- Core Idea: 当 best-so-far 结果在 nearest neighbor 的 $\epsilon$ 邻域内时提前停止
- Advantages: 简单，有理论保证
- Disadvantages: 保守，加速有限
- Why Chosen: 代表 early-stopping 策略基线

## Baseline 3: $\delta\epsilon$-search
- Name: $\delta\epsilon$-search
- Reference Paper: [16]
- Core Idea: 扩展 $\epsilon$-search，基于估计的成对距离分布支持置信水平 $\delta$
- Advantages: 提供概率保证
- Disadvantages: 需要估计距离分布，加速有限
- Why Chosen: 代表概率 early-stopping 基线

## Baseline 4: ProS (Progressive Search)
- Name: ProS
- Reference Paper: [14, 22]
- Core Idea: 使用机器学习模型基于查询和 best-so-far 距离预测何时停止搜索
- Advantages: 数据驱动的停止策略
- Disadvantages: 模型训练困难（目标范围大 $[10^2, 10^5]$），难以一致达到高 recall
- Why Chosen: 代表 ML-based early-stopping 基线

## Baseline 5: LT (Learned Terminator)
- Name: LT
- Reference Paper: [33]
- Core Idea: 使用专家设计的特征集预测 kNN 图搜索的停止条件
- Advantages: 在图索引上有效
- Disadvantages: 特征集为图索引设计，不适用于树形索引；需要为新索引重新设计特征
- Why Chosen: 代表 kNN 图搜索的 learned stopping 方法

## Baseline 6: LR (Learned Reordering)
- Name: LR (Learned Reordering) - Optimal Reordering
- Reference Paper: [26]
- Core Idea: 通过预测叶节点包含最近邻的概率重排序访问顺序
- Advantages: 理论上可减少搜索节点
- Disadvantages: 加速有限（最近邻在第一个访问的节点）
- Why Chosen: 代表 reordering 策略的上界（optimal reordering，即最近邻在第一个访问叶节点）

---

# Innovation Extraction

Existing Limitation:
现有树形序列索引的 node summarization-based lower bounds 不够紧致，导致剪枝效率低（论文观察到仅 23% 剪枝率）；大量搜索时间浪费在找到最近邻后验证没有更优结果。

Innovation:
1. 首次将 learned filters 引入树形序列索引，用 MLP 预测 node-wise nearest neighbor distance 作为更紧致的剪枝下界
2. 将叶节点选择形式化为 knapsack 问题，使用贪心算法高效选择最优叶节点子集
3. 提出 twofold training data generation（global + local）解决训练目标值域不平衡问题
4. 提出 conformal auto-tuner 机制使 filter 预测支持用户指定的查询质量目标（首次将 conformal regression 引入 learned index 领域）

Technical Effect:
- 剪枝率提升至最高 20x（ASTree 从 ~23% 到 ~90%+）
- 搜索时间加速至最高 32x（DSTree on RandWalk, 20% noise）
- DSTree 平均加速 9.2x (25M) 到 13.6x (100M)
- MESSI 平均加速 2.7x
- 维持 99% target recall

Applicable Scenario:
- 大规模静态数据序列集合的 k-NN 相似性搜索
- 适用于任何树形序列索引（DSTree、MESSI/iSAX 已验证）
- 用户可指定每次查询的质量目标

Potential Patent Keywords:
- Learned Filter / 学习过滤器
- Node-wise Nearest Neighbor Distance Prediction / 节点级最近邻距离预测
- Conformal Auto-tuner / 一致性自调谐器
- Leaf Node Selection via Knapsack / 基于背包问题的叶节点选择
- Twofold Training Data Generation / 双重训练数据生成
- Tree-based Index Pruning Enhancement / 树形索引剪枝增强

---

# Implementation Hints

Core Modules:
1. Tree-based index (DSTree/MESSI backbone)
2. MLP filter model (libtorch)
3. Leaf node selection module (knapsack greedy solver)
4. Training data generation (global + local)
5. Conformal auto-tuner (spline regression via gsl)
6. Parallel training using CUDA streams (16 threads)

External Dependencies: libtorch/1.13.1, cuda/11.2, gsl/2.7.2

Implementation Notes:
- 训练数据收集采用 two-pass 策略：第一轮分离所有有 filter 的叶节点并行计算 node-wise distances；第二轮搜索全局查询
- 多线程 filter 训练：每个线程分配一个 CUDA stream，16 线程并行
- 质量目标缓存：hash table 避免重复计算相同 $Q$

Known Difficulties:
- 过滤预测值的训练目标值域不平衡（全局查询产生的 $d_L$ 集中在较大范围，而实际最近邻距离在较小范围）
- MESSI 多线程环境下 GPU 资源竞争导致 filter 加速效果被部分抵消
- Little calibration examples (300) 可能导致 conformal auto-tuner 统计不均衡

Edge Cases:
- 小噪声查询（10%, 20%）：最近邻距离很小，挑战 conformal auto-tuner 的精度
- 小数据集：filter 推理开销可能超过扫描开销
- 用户可选择 disable learned filters（保证 100% recall）

Memory Considerations:
- Filter 模型参数额外存储 < 5% 数据大小
- GPU 显存限制 filter 数量
- 100M 数据集上 DSTree 19K 个 filter，MESSI 18K 个 filter

---

# Mapping to C++ Components

Suggested Classes:
- `LeaFiEnhancedIndex`：LeaFi-enhanced 索引主类
- `LearnedFilter`：单个 learned filter（MLP 封装）
- `ConformalAutoTuner`：conformal auto-tuner（spline regression 封装）
- `LeafNodeSelector`：叶节点选择器（knapsack solver）
- `TrainingDataGenerator`：训练数据生成器
- `SearchEngine`：LeaFi 增强搜索引擎

Suggested Structs:
- `NodeWiseDistance`：$\{d_{bsf}, d_L\}$ pair
- `FilterConfig`：$\{w, t_F, t_S, th, a\}$ filter 配置
- `QualityTarget`：$\{Q, offset\}$ 质量目标配置
- `SearchResult`：$\{S_c, d(S_q, S_c)\}$ search result

Suggested Enums:
- Not explicitly needed

Suggested Interfaces:
- `ITreeIndex`：树形索引接口（支持 DSTree 和 MESSI）
- `IFilterModel`：filter 模型接口（支持 MLP/CNN/RNN）
- `IDistanceMeasure`：距离度量接口（Euclidean, DTW）

Suggested Modules:
- `leaf_selector`：叶节点选择模块
- `data_generator`：训练数据生成模块
- `filter_trainer`：filter 训练模块
- `auto_tuner`：conformal auto-tuner 模块
- `search`：搜索模块
- `gpu_manager`：GPU 显存管理模块

---

# Reproduction Difficulty

Difficulty: Medium

Reason: 需要理解树形序列索引（DSTree/MESSI）、conformal regression、CUDA 多线程编程；算法描述相对完整，但缺少部分实现细节

Main Bottlenecks:
- 原始树形索引（DSTree/MESSI）的完整实现
- Conformal auto-tuner 的 spline regression 拟合实现
- Two-pass training data generation 的并行化
- GPU 显存管理和 CUDA stream 调度
- Baseline methods 的复现和超参数 tuning

Missing Details in Paper:
- 原始 DSTree/MESSI 索引的具体实现细节（引用原论文）
- 训练数据中高斯噪声的具体参数
- Conformal auto-tuner 中 simulated search 的具体实现
- 多线程环境下 GPU 竞争的具体处理
- Query noise 生成的具体实现（对随机均匀样本添加噪声）
- 操作系统版本
- Random seed
- 运行次数和预热信息

---

# One Sentence Summary

LeaFi 是第一个将 learned filters（MLP 模型）插入树形序列索引叶节点以预测更紧致距离下界的方法，结合 conformal auto-tuner 支持查询级可配置召回率目标，实现最高 32x 搜索加速。

---

# Extraction Quality Checklist

- [x] 所有公式已提取（Equation 1-4 + 8 个非编号公式）
- [x] 所有算法已提取（Algorithm 1, 2, 3, 4）
- [x] 所有数据结构已提取（6 个数据结构）
- [x] 所有实验参数已提取
- [x] 所有 Baseline 已提取（6 个 baselines）
- [x] 所有评价指标已提取（3 个指标）
- [x] 所有时序特征已提取
- [x] 所有索引结构已提取
- [x] 未使用论文外推测
