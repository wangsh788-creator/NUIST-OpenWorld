// Both HUD passes share this decision. The active bus ride or stop always takes priority.
const bool sportFocus = full && roam && M->bSportsMap && !M->BusUI.open && !linePassenger &&
                        campusLine.state.waiting < 0;
// Inside localMap after segmentOnMap, before the fence / POI layers.
if (!sportFocus && hasLine && (full || linePassenger || campusLine.state.waiting >= 0 ||
                (pose.p - campusLine.pose().p).size2() < 550.0 * 550.0)) {
    const auto& ring = campusLine.path;
    const bool traceLine = linePassenger || campusLine.state.waiting >= 0 || (full && M->BusUI.open);
    const size_t stride = size < 500.0 ? 2 : size < 1200.0 ? 4 : 7;
    if (ring.size() > 1)
        for (int pass = traceLine ? 0 : 1; pass < 2; ++pass) {
            for (size_t first = 0; first + 1 < ring.size(); first += stride) {
                const auto a = at(ring[first]), b = at(ring[std::min(first + stride, ring.size() - 1)]);
                const double thickness = pass == 0 ? (full ? 6.0 : 4.0) : traceLine ? (full ? 3.0 : 2.2) : 1.65;
                segmentOnMap(a, b, pass == 0 ? lineDark : lineTeal, thickness,
                             pass == 0   ? 0.72
                             : traceLine ? 0.94
                                         : 0.57);
            }
        }
}
