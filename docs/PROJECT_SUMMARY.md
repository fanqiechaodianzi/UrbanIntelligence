# 项目概要
CSV → POIRepository（vector、HashTable）→ AvlSpatialIndex → rankCandidates（AVL排序）→ WeightedGraph、最近邻与2-opt → PlanValidator、GroupTimeCoordinator、ScheduleBuilder → PlanResult；再由 RequestIO、Session 和 LocalServer 输出，网页支持编辑和撤销重做。
