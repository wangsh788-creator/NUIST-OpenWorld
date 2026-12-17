if (Shot.StartsWith(TEXT("group07"))) {
    EnableFreedom();
    const int pick = FMath::Clamp(Shot.Len() > 7 ? int(Shot[7] - TEXT('0')) : 4, 0, 4);
    Person.Gender = Shot.Contains(TEXT("girl")) ? 1 : 0;
    ApplyLook();
    const bool court07 = Shot.Contains(TEXT("court"));
    const bool lake07 = Shot.Contains(TEXT("track"));
    const auto origin07 = court07  ? nl::V{-1331.74, 5.8}
                          : lake07 ? nl::V{-2514.7084, 644.74}
                                   : nl::V{-1526.86, 266.45};
    SendTo(origin07, court07 ? 1.43 : 3.015, City.ground(origin07).h);
    WorldTime = 18.63;
    Sim->skytime = Shot.Contains(TEXT("night")) ? 1157.0 : 1062.0;
    if (Shot.Contains(TEXT("locked"))) {
        bSandbox = false;
        Sim->unrestricted = false;
    }
    if (Shot.Contains(TEXT("wave")) || Shot.Contains(TEXT("vee")) || Shot.Contains(TEXT("crouch"))) {
        Sim->requestPosture(Shot.Contains(TEXT("wave")) ? 3 : Shot.Contains(TEXT("vee")) ? 6 : 1);
        for (int i = 0; i < 56; ++i)
            Sim->tick(1.0 / 60, {});
    }
    Act(nl::ui::Camera);
    SelectCompany(pick);
    PortraitFriends.animation = Shot.Contains(TEXT("wave"))    ? 2
                                : Shot.Contains(TEXT("vee"))   ? 3
                                : Shot.Contains(TEXT("still")) ? 1
                                                               : 0;
    if (Shot.Contains(TEXT("zoom")))
        PhotoFov = 37.0;
    if (Shot.Contains(TEXT("orbit"))) {
        PortraitYaw += 0.52;
        PortraitPitch = -0.215;
    }
    ToastTime = 0.0;
    return;
}
