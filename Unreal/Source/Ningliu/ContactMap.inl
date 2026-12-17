// Within localMap, before the player arrow. Independent of Pin and Goal.
if (M->Contacts.tracked() >= 0 && !(full && M->BusUI.open)) {
    const auto destination = M->Contacts.guide(M->Contacts.tracked(), M->ContactHere());
    if (destination.valid) {
        const auto q = at({destination.point.x, destination.point.z});
        const double radius = full ? 13.0 : 9.0;
        if (inside(q, radius + 3.0)) {
            diamond(q.x, q.z, radius + 2.0, BlueBlack);
            diamond(q.x, q.z, radius, 0xbea7ff);
            if (full) {
                word(TEXT("N"), q.x, q.z, 14.0, Ink, true, 0.5, 1.0, false, 16.0);
                if (inside(q, 111.0) && q.z > y + 58.0) {
                    rect(q.x - 105.0, q.z - 47.0, 210.0, 28.0, BlueBlack, 0.91);
                    word(UTF8_TO_TCHAR(destination.label), q.x, q.z - 33.0, 16.0, Ivory, true, 0.5, 1.0, false,
                         199.0);
                }
            } else
                rect(q.x - 2.0, q.z - 2.0, 4.0, 4.0, Ink, 0.94);
        }
    }
}
