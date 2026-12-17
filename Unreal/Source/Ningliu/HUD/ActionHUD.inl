// Placed before the normal classroom/map HUD so a pending conversation
// also works when the interrupted player was in the middle of a lesson.
if (page == ENLPage::Play && M->bHUD) {
    const auto& record = M->Record;
    const auto& action = M->Action;
    const auto& drill = action.drill;
    using Stage = nl::Conduct::Stage;
    using Phase = nl::Sparring::Phase;
    using Outcome = nl::Action::Result;
    const uint32 coral = 0xff916c;
    const auto* call = M->Response.current();
    if (call && !record.pending() && !drill.active()) {
        const bool chasing = call->here();
        const double gap = call->distanceTo(M->ResponseTarget());
        const double y = roam ? 128.0 : 43.0;
        const uint32 color = chasing ? coral : Sky;
        const double ratio = chasing ? gap / nl::Arrival::escapeDistance : call->age / call->duration;
        const auto status = chasing ? TEXT("民警正在追击") : TEXT("民警正在赶来");
        const auto read = chasing ? FString::Printf(TEXT("相距 %.1f 米"), gap)
                                  : FString::Printf(TEXT("%.1f 秒后到场"), call->remaining());
        rect(C - 166, y, 332, 73, BlueBlack, 0.93);
        rect(C - 166, y, 4, 73, color);
        word(status, C - 145, y + 22, 18, Ivory, true);
        word(read, C + 145, y + 22, 17, color, true, 1.0);
        word(TEXT("与民警相距超过 100 米即可脱身"), C - 145, y + 51, 15, Pale, true);
        rect(C - 162, y + 70, 328 * nl::clamp(ratio, 0.0, 1.0), 3, color);
        if (call->visible() && call->sameFloor(M->School) && !M->bRide) {
            FVector2D point;
            if (M->PC() && M->PC()->ProjectWorldLocationToScreen(
                               FNLScene::World(call->officer.p, call->officer.h + 2.14), point, true)) {
                const double u = point.X / s, v = point.Y / s;
                if (u > 80.0 && u < W - 80.0 && v > y + 88.0 && v < H - 124.0) {
                    diamond(u, v, 6.0, color);
                    rect(u - 41.0, v - 38.0, 82.0, 25.0, BlueBlack, 0.85);
                    word(TEXT("民警"), u, v - 25.0, 15, Ivory, true, 0.5);
                }
            }
        }
    }
    if (record.pending()) {
        const uint32 accent = record.police ? Sky : Amber;
        const FString where = record.police ? TEXT("派出所   /   接待大厅") : TEXT("学院   /   辅导员办公室");
        const FString involved = M->RoleName(record.whom);
        if (!record.inside()) {
            const double k = nl::ease((record.elapsed - 0.72) / 0.52);
            rect(0, 0, W, H, BlueBlack, 0.16 + 0.84 * k);
            word(TEXT("已被民警拦下"), C, H * 0.704, 32, Ivory, true, 0.5, 1.0, true);
            word(TEXT("前往   ") + where, C, H * 0.763, 20, accent, true, 0.5, 1.0, true);
            return;
        }
        const bool approach = record.stage == Stage::Approach;
        const bool signedOff = record.stage == Stage::Signed;
        const FString staff = record.police ? TEXT("值班民警") : TEXT("辅导员");
        const int minute = int(record.when);
        const FString clock = FString::Printf(TEXT("%02d:%02d"), minute / 60, minute % 60);
        rect(39, 36, 373, 53, BlueBlack, 0.91);
        rect(39, 36, 4, 53, accent);
        word(where, 61, 62, 19, Ivory, true);
        word(clock, 391, 62, 17, accent, true, 1.0);
        const double left = C - 479, y = H - 177;
        rect(left, y, 958, 142, BlueBlack, 0.939);
        rect(left, y, 4, 142, accent);
        word(staff, left + 28, y + 28, 18, accent, true);
        word(FString::Printf(TEXT("耽搁   %d 分钟"), record.minutes()), left + 932, y + 28, 16, Pale, true,
             1.0);
        FString speech, verb, caption;
        if (approach) {
            speech = record.police
                         ? TEXT("先过来登记。请说说刚才和") + involved + TEXT("发生了什么。")
                         : M->Person.Name + TEXT("，同学们都在等你。你先到桌前来，我们聊聊刚才的事。");
            caption = record.nearDesk() ? TEXT("已到桌前")
                      : record.guided   ? TEXT("正在走向接待桌")
                                        : TEXT("WASD   走到桌前");
            verb = record.nearDesk() ? TEXT("查看记录") : TEXT("走近交谈");
        } else if (!signedOff) {
            speech = record.police ? TEXT("请核对笔录。你在 ") + clock + TEXT(" 和") + involved +
                                         TEXT("发生冲突，双方现已分开。")
                                   : TEXT("你在 ") + clock + TEXT(" 和") + involved +
                                         TEXT("发生冲突。学院决定给予警告处分。请签收。");
            caption = record.police ? TEXT("本次笔录将保留在手机里。") : TEXT("再次动手，将转交派出所处理。");
            verb = record.police ? TEXT("签字确认") : TEXT("签收处分");
        } else {
            speech = record.police ? TEXT("笔录已经签好。遇到争执，先离开现场，找人帮忙。")
                                   : TEXT("知道了就好。下次遇到矛盾先来找我，别再冲动。");
            caption = FString::Printf(TEXT("已签字      警告处分  %d 次      派出所记录  %d 次"), record.school,
                                      record.visits);
            verb = TEXT("返回旅程");
        }
        word(speech, left + 28, y + 65, 22, Ivory, true, 0, 1, false, 904.0);
        word(caption, left + 28, y + 111, 16, Pale, false, 0, 1, false, 679.0);
        rect(left + 742, y + 91, 187, 37, accent);
        word(TEXT("F    ") + verb, left + 835, y + 109, 17, Ink, true, 0.5);
        return;
    }
    if (action.arming) {
        const auto* other = action.find(action.lock);
        const double ratio = nl::clamp(action.confirm / nl::Action::pressTime, 0.0, 1.0);
        rect(C - 258, H - 144, 516, 101, BlueBlack, 0.95);
        word(TEXT("将对") + (other ? M->RoleName(other->role) : FString(TEXT("对方"))) + TEXT("动手"), C,
             H - 116, 21, coral, true, 0.5);
        word(TEXT("松开左键取消     动手会引来民警，被抓后将受处分或做笔录"), C, H - 79, 17, Ivory, true, 0.5);
        rect(C - 258, H - 48, 516, 5, Deep);
        rect(C - 258, H - 48, 516.0 * ratio, 5, coral);
        return;
    }
    if (roam && action.posing()) {
        if (drill.active()) {
            const bool warn = drill.phase == Phase::Feint;
            rect(C - 214, 31, 428, 74, BlueBlack, 0.91);
            word(TEXT("你"), C - 191, 57, 17, Ice, true);
            word(TEXT("陪练"), C + 191, 57, 17, Amber, true, 1.0);
            word(FString::Printf(TEXT("%d     /     %d"), drill.points, drill.against), C, 58, 29, Ivory, true,
                 0.5);
            for (int i = 0; i < nl::Sparring::limit; i++) {
                rect(C - 191 + i * 25, 85, 20, 5, i < drill.points ? Ice : 0x365057);
                rect(C + 171 - i * 25, 85, 20, 5, i < drill.against ? Amber : 0x365057);
            }
            word(TEXT("先得 5 分"), C, 88, 13, Pale, true, 0.5);
            word(TEXT("体育馆   /   陪练"), 39, 58, 18, Ivory, true, 0.0, 1.0, true);
            word(TEXT("U   结束陪练"), W - 39, 58, 17, Ivory, true, 1.0, 1.0, true);
            if (drill.over()) {
                rect(C - 241, H - 151, 482, 114, BlueBlack, 0.927);
                word(drill.phase == Phase::Won ? TEXT("本局获胜") : TEXT("陪练获胜"), C, H - 115, 28, Sun, true,
                     0.5);
                word(TEXT("Enter    再来一局          U    离开"), C, H - 70, 18, Ivory, true, 0.5);
            } else if (warn || drill.phase == Phase::Ready || drill.protects()) {
                const FString hint = warn               ? TEXT("注意来拳")
                                     : drill.protects() ? TEXT("对方在防守")
                                                        : TEXT("准备");
                badge(hint, C - 66, 112, 132, 35, warn ? coral : Ivory, Ink);
            }
            if (drill.playerPain > 0.0) {
                fade(0, 0, W * 0.19, H, 0xb74328, 0.36 * drill.playerPain / 0.446, 0.0);
                fade(W * 0.81, 0, W * 0.19, H, 0xb74328, 0.0, 0.36 * drill.playerPain / 0.446);
            }
        } else {
            const auto* other = action.find(action.marked);
            rect(39, 39, 266, 63, BlueBlack, 0.84);
            word(TEXT("自由漫游"), 57, 56, 15, Ice, true);
            word(other ? M->RoleName(other->role) : TEXT("空手练习"), 57, 83, 19, Ivory, true);
            if (action.chain > 1)
                word(FString::Printf(TEXT("%d 连击"), action.chain), 285, 80, 19, Sun, true, 1.0);
        }
        if (!drill.over()) {
            const auto result = action.feedback;
            FString effect;
            switch (result) {
                case Outcome::Empty:
                    effect = TEXT("挥空");
                    break;
                case Outcome::Touch:
                    effect = action.chain > 1 ? FString::Printf(TEXT("%d 连击"), action.chain) : TEXT("命中");
                    break;
                case Outcome::Stumble:
                    effect = TEXT("失去平衡");
                    break;
                case Outcome::Parry:
                    effect = TEXT("被格挡");
                    break;
                case Outcome::Duck:
                    effect = TEXT("避开");
                    break;
                case Outcome::Clipped:
                    effect = TEXT("对方得分");
                    break;
                case Outcome::Guarded:
                    effect = TEXT("格挡成功");
                    break;
                default:
                    if (action.braced())
                        effect = TEXT("防守");
                    break;
            }
            if (!effect.IsEmpty()) {
                const bool cooldown = result != Outcome::None;
                const double intensity = cooldown ? nl::ease(action.tint / 0.14) : 1.0;
                word(effect, C, H - 130 + 11.0 * action.tint, 24, result == Outcome::Clipped ? coral : Ivory,
                     true, 0.5, intensity, true);
            }
            if (M->bGuide) {
                rect(C - 343, H - 84, 686, 45, BlueBlack, 0.89);
                word(TEXT("左键   连击       右键   防守       按住右键 + 空格   闪避       A / D   选择方向"),
                     C, H - 62, 17, Ivory, true, 0.5);
            }
        }
        return;
    }
}
