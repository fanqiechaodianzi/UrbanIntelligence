# 公共接口（修复版）
所有 C++ 公共类型与接口在 namespace weekend 中，唯一数据定义为 include/Models.h。
- 成员1：POIRepository::loadCSV(const std::string&), all() const -> const vector<POI>&, findById(const POIId&) const -> const POI*, findByName(const std::string&) const -> vector<POIId>, findByCategory(POICategory) const -> vector<POIId>。保持原签名。
- 成员2：AvlSpatialIndex(const vector<POI>&), searchNearby(const GeoPoint&, double radiusMeters) const -> vector<POIId>；纬度剪枝 + Haversine。
- 成员3：rankCandidates(const UserRequest&, const vector<POI>&, int) -> vector<Candidate>；TopKHeap.h 内实际使用 AvlRankTree。
- 成员4：geographicDistanceMeters(const GeoPoint&, const GeoPoint&) -> double；estimateTravel(const GeoPoint&, const GeoPoint&, bool) -> TravelCost；generatePlans(const UserRequest&, const vector<Candidate>&, const RouteEvaluator&) -> PlanResult。
- 成员5：validateRequest(const UserRequest&) -> vector<string>；routeError(const UserRequest&, const RouteDraft&, const CandidateIndex&) -> string；setCommonWindow(const UserRequest&, const GeoPoint&, const GeoPoint&, Plan&) -> optional<int>；evaluateRoute(const UserRequest&, const vector<Candidate>&, const RouteDraft&, PlanStyle) -> optional<Plan>；runPlanning(const UserRequest&, const POIRepository&, const AvlSpatialIndex&) -> PlanResult。
- TravelModeScope 保存当前交通方式并在离开作用域时恢复。全组模式用于站间移动，个人模式仅用于首站和返程。estimateTravel 保持原签名，交通选择由作用域注入。
- RequestIO.h：readRequestJson(stream, TravelSettings&) 等三种重载；writeResultJson(stream, result, repository)。
- Session：executeCommand(editor, JSON)，catalogJson(repo)；LocalServer：GET /api/places、POST /api/plan（X-Weekend-Session）。
