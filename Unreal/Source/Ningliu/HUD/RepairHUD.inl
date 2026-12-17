if (page == ENLPage::Repairs && !M->Damage.sites.empty()) {
    const double x = C - 553.0, y = Y - 309.0;
    const int count = int(M->Damage.sites.size());
    const int chosen = FMath::Clamp(M->RepairIndex, 0, count - 1);
    const auto& damage = M->Damage.sites[chosen];
    const int type = M->RepairType(chosen);
    const TCHAR* labels[] = {TEXT("树木倒伏"), TEXT("玻璃破裂"), TEXT("墙体坍塌"), TEXT("围栏受损")};
    const TCHAR* verbs[] = {TEXT("清走倒木，补植树木"), TEXT("清理碎片，换上新玻璃"),
                            TEXT("清运碎石，修补墙体"), TEXT("修复基座，重新安装护栏")};
    const uint32 colors[] = {Ice, Sky, Amber, 0xf59974};
    int counts[4] = {};
    for (int i = 0; i < count; ++i)
        ++counts[M->RepairType(i)];
    rect(0, 0, W, H, BlueBlack, 0.59);
    rect(x, y, 1106, 618, 0x081e2c, 0.988);
    rect(x, y, 1106, 4, Ice);
    word(TEXT("校园报修"), x + 37, y + 55, 33, Ivory, true);
    word(roam ? TEXT("自由漫游   /   临时场景") : TEXT("新生报到   /   维修结果保存到旅程"), x + 222, y + 58,
         17, Ice);
    button(nl::ui::CloseRepairs, x + 910, y + 29, 160, 48, TEXT("返回"), TEXT("Esc"));
    line(x + 36, y + 102, x + 1070, y + 102, Ice, 1.0, 0.31);
    const double left = x + 36.0, right = x + 616.0;
    const auto color = colors[type];
    localMap(left, y + 128, 544, 319, damage.point, 405.0, false);
    const auto p = nl::V{left + 272, y + 287.5};
    for (int i = 0; i < count; ++i)
        if (i != chosen) {
            const nl::V q = p + (M->Damage.sites[i].point - damage.point) * (544.0 / 405.0);
            if (q.x >= left + 20 && q.x <= left + 525 && q.z >= y + 170 && q.z <= y + 421)
                diamond(q.x, q.z, 6.0, colors[M->RepairType(i)], 0.76);
        }
    diamond(p.x, p.z, 16.0, color);
    badge(labels[type], p.x - 60, p.z - 64, 120, 35, color, BlueBlack);
    word(FString::Printf(TEXT("现场 %02d  /  %02d"), chosen + 1, count), left, y + 482, 18, Ice, true);
    word(M->RepairPlace(chosen), left + 545, y + 482, 19, Ivory, true, 1.0, 1.0, false, 365.0);
    word(FString::Printf(TEXT("待处理  ·  %d 处"), count), right, y + 147, 23, Ivory, true);
    for (int j = 0; j < 4; ++j) {
        const double y0 = y + 182 + 44 * j;
        if (j == type) {
            rect(right - 4, y0 - 3, 463, 43, Deep);
            rect(right - 4, y0 - 3, 3, 43, color);
        }
        diamond(right + 20, y0 + 17, 6.0, colors[j]);
        word(labels[j], right + 45, y0 + 17, 17, j == type ? colors[j] : Pale, j == type);
        word(FString::Printf(TEXT("%02d"), counts[j]), x + 1045, y0 + 17, 19, j == type ? colors[j] : Pale,
             true, 1.0);
    }
    line(right, y + 369, x + 1070, y + 369, Ice, 1.0, 0.29);
    word(verbs[type], right, y + 401, 20, color, true);
    const int vehicle = M->RepairVehicle();
    const bool ready = M->MayRepair();
    if (ready) {
        word(TEXT("维修范围已腾空，可一次修复全部地点。"), right, y + 441, 17, Pale);
        word(roam ? TEXT("返回主线时，漫游中的变化会自动撤销。")
                  : TEXT("现场恢复后，已登记的事故用时仍会保留。"),
             right, y + 476, 16, Pale);
    } else if (vehicle >= 0) {
        const auto car = M->Sim->cars[vehicle].type;
        const TCHAR* name = car == nl::Type::Scooter ? TEXT("电动车")
                            : car == nl::Type::Sedan ? TEXT("轿车")
                                                     : TEXT("小公交");
        word(FString(TEXT("请先将")) + name + TEXT("移出维修范围。"), right, y + 441, 18, Sun, true);
        word(TEXT("移车后按 End 可重新打开报修。"), right, y + 476, 16, Pale);
    } else {
        word(TEXT("请先结束活动，并到室外安全位置。"), right, y + 441, 18, Sun, true);
        word(TEXT("留意树根和墙边，离开修复范围再报修。"), right, y + 476, 16, Pale);
    }
    if (count > 1) {
        button(nl::ui::PreviousRepair, left, y + 525, 151, 54, TEXT("上一处"), TEXT("A"));
        button(nl::ui::NextRepair, left + 164, y + 525, 151, 54, TEXT("下一处"), TEXT("D"));
    } else
        word(TEXT("选中地点已在图中标出"), left, y + 551, 17, Pale);
    button(nl::ui::LocateRepair, left + 329, y + 525, 215, 54, TEXT("地图定位"), TEXT("M"));
    if (ready)
        button(nl::ui::RepairAll, right, y + 525, 454, 54, TEXT("确认修复全部地点"), TEXT("End"), true);
    else if (vehicle >= 0)
        button(nl::ui::ShowObstruction, right, y + 525, 454, 54, TEXT("查看待移车辆"), TEXT("K"), true);
    else
        button(nl::ui::ResumePlay, right, y + 525, 454, 54, TEXT("返回校园"), TEXT("Esc"), true);
    return;
}
