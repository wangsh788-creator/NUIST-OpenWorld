// Within localMap, before the player arrow. Independent of Pin and Goal.
        if(M->Contacts.tracked()>=0&&!(full&&M->BusUI.open)){
            const auto destination=M->Contacts.guide(M->Contacts.tracked(),M->ContactHere());
            if(destination.valid){
                const auto q=at({destination.point.x,destination.point.z});
                const double radius=full?13.:9.;
                if(inside(q,radius+3.)){
                    diamond(q.x,q.z,radius+2.,BlueBlack);
                    diamond(q.x,q.z,radius,0xbea7ff);
                    if(full){
                        word(TEXT("N"),q.x,q.z,14.,Ink,true,.5,1.,false,16.);
                        if(inside(q,111.)&&q.z>y+58.){
                            rect(q.x-105.,q.z-47.,210.,28.,BlueBlack,.91);
                            word(UTF8_TO_TCHAR(destination.label),q.x,q.z-33.,16.,Ivory,true,.5,1.,false,199.);
                        }
                    }else rect(q.x-2.,q.z-2.,4.,4.,Ink,.94);
                }
            }
        }
