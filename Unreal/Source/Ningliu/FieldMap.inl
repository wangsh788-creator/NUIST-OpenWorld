// Draw site numbers on the large campus map. The minimap keeps only the
// active marker. Avoid the E1 timetable and the violet invitation marker.
if (!(full && M->BusUI.open)) {
    using Sites = nl::WeatherNotebook;
    const auto invitation = M->Contacts.guide(M->Contacts.tracked(), M->ContactHere());
    for (int site = 0; site < Sites::count; ++site) {
        const bool chosen = M->FieldBook.tracked() == site;
        if (!chosen && (!full || size > 2650.0))
            continue;
        const auto q = at(Sites::site(site).spot.p);
        const double span = full ? (chosen ? 14.0 : 11.0) : 7.0;
        if (!inside(q, span + 4.0) || q.z > y + h - 38.0)
            continue;
        if (invitation.valid && (q - at({invitation.point.x, invitation.point.z})).size2() < 1200.0)
            continue;
        // At low zoom prefer the active site in the close 2 / 3 pair.
        if (!chosen && (site == 1 || site == 2)) {
            const int other = 3 - site;
            const bool nextToGoal = M->FieldBook.tracked() == other;
            if ((nextToGoal || site == 2) &&
                (q - at(Sites::site(other).spot.p)).size2() < (nextToGoal ? 1120.0 : 850.0))
                continue;
        }
        const uint32 hue = chosen ? Sky : M->FieldBook.entry(site).seen() ? Ice : 0x306580;
        rect(q.x - span - 2.0, q.z - span - 2.0, 2.0 * span + 4.0, 2.0 * span + 4.0, BlueBlack, 0.95);
        rect(q.x - span, q.z - span, 2.0 * span, 2.0 * span, hue);
        if (full)
            word(FString::FromInt(site + 1), q.x, q.z, 16.0,
                 chosen || M->FieldBook.entry(site).seen() ? Ink : White, true, 0.5);
        else
            rect(q.x - 2.0, q.z - 2.0, 4.0, 4.0, Ink);
    }
}
