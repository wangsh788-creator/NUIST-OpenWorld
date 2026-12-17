// Validate actual Unreal transforms. A positive input must turn and
// bank to the local right, independent of camera bearing and wardrobe.
{
    double worstPalm = 0.0;
    for (int sex : {0, 1})
        for (int bike : {1, 4})
            for (double direction : {1.0, -1.0, 0.0}) {
                SetTestShot(TEXT("leanstraight"));
                Person.Gender = sex;
                Person.Glasses = true;
                FreeWarp({nl::hall::world(-4.0, -100.0), 0.055, -nl::hall::angle}, bike);
                auto& v = Sim->cars[bike];
                v.speed = 7.0;
                v.vel = nl::front(v.pose.ang) * 7.0;
                auto& P = People[sex];
                auto& Bike = Cars[bike];
                nl::Commands key;
                key.throttle = 1.0;
                key.steer = direction;
                for (int k = 0; k < 39; ++k)
                    frame(1.0 / 60.0, key);
                bFirst = false;
                UpdateVisuals(1.0 / 60.0);
                const auto* Bar = Bike.Bones.FindRef(TEXT("steering"));
                const auto* Wheel = Bike.Bones.FindRef(TEXT("wheelF"));
                if (!expectResult(Bar && Wheel && P.Root->IsVisible(),
                                  TEXT("steering column and rider present")))
                    continue;
                const auto right =
                    FRotator(0, FMath::RadiansToDegrees(v.pose.ang), 0).RotateVector(FVector::RightVector);
                const double fork = FVector::DotProduct(Bar->GetForwardVector(), right);
                const double tilt = FVector::DotProduct(Bike.Root->GetUpVector(), right);
                const double rider =
                    FVector::DotProduct(P.Bones.FindChecked(TEXT("head"))->GetComponentLocation() -
                                            Bike.Root->GetComponentLocation(),
                                        right);
                if (direction) {
                    expectResult(direction * nl::turn(v.pose.ang + nl::hall::angle) > 0.22 &&
                                     direction * fork > 0.19,
                                 TEXT("steers and travels into turn"));
                    expectResult(tilt * direction > 0.16 && rider * direction > 21.0,
                                 TEXT("scooter and rider bank into same turn"));
                } else
                    expectResult(std::abs(fork) < 0.001 && std::abs(tilt) < 0.001 && std::abs(rider) < 1.0,
                                 TEXT("neutral rider aligned"));
                for (int d : {-1, 1}) {
                    const auto* fore = P.Bones.FindChecked(d < 0 ? TEXT("foreArmL") : TEXT("foreArmR"));
                    const auto grip =
                        Bar->GetComponentTransform().TransformPosition(FVector(-15.15, d * 27.9, 42.45));
                    const auto palm = fore->GetComponentTransform().TransformPosition(
                        sex ? FVector(7.04, d * 1.93, -31.18) : FVector(7.29, d * 1.51, -33.3));
                    worstPalm = std::max(worstPalm, (palm - grip).Size());
                    expectResult((palm - grip).Size() < 2.4, TEXT("both palms on moving grips"));
                }
                bFirst = true;
                UpdateVisuals(1.0 / 60.0);
                expectResult(!P.Bones.FindChecked(TEXT("head"))->IsVisible() &&
                                 !P.Bones.FindChecked(TEXT("bag"))->IsVisible() &&
                                 P.Bones.FindChecked(TEXT("foreArmR"))->IsVisible(),
                             TEXT("eyes behind handlebars"));
                bFirst = false;
                UpdateVisuals(1.0 / 60.0);
                expectResult(P.Bones.FindChecked(TEXT("head"))->IsVisible() &&
                                 P.Bones.FindChecked(TEXT("glasses"))->IsVisible() &&
                                 P.Bones.FindChecked(TEXT("bag"))->IsVisible(),
                             TEXT("restored third person kit"));
                for (int k = 0; k < 88; ++k)
                    frame(1.0 / 60.0);
                UpdateVisuals(1.0 / 60.0);
                expectResult(std::abs(v.steer) < 1.0e-6 && std::abs(v.roll) < 0.001,
                             TEXT("recenters on release"));
            }
    UE_LOG(LogTemp, Display, TEXT("N219 VERIFY turn and bank 12 combinations, largest hand error %.3f cm"),
           worstPalm);
}
