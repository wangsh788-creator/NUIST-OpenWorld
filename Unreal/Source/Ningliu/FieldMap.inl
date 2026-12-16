// Draw site numbers on the large campus map. The minimap keeps only the
// active marker. Avoid the E1 timetable and the violet invitation marker.
        if(!(full&&M->BusUI.open)){
            using Sites=nl::WeatherNotebook;
            const auto invitation=M->Contacts.guide(M->Contacts.tracked(),M->ContactHere());
            for(int site=0;site<Sites::count;++site){
                const bool chosen=M->FieldBook.tracked()==site;
                if(!chosen&&(!full||size>2650.))continue;
                const auto q=at(Sites::site(site).spot.p);
                const double span=full?(chosen?14.:11.):7.;
                if(!inside(q,span+4.)||q.z>y+h-38.)continue;
                if(invitation.valid&&(q-at({invitation.point.x,invitation.point.z})).size2()<1200.)continue;
                // At low zoom prefer the active site in the close 2 / 3 pair.
                if(!chosen&&(site==1||site==2)){
                    const int other=3-site;
                    const bool nextToGoal=M->FieldBook.tracked()==other;
                    if((nextToGoal||site==2)&&(q-at(Sites::site(other).spot.p)).size2()<(nextToGoal?1120.:850.))
                        continue;
                }
                const uint32 hue=chosen?Sky:M->FieldBook.entry(site).seen()?Ice:0x306580;
                rect(q.x-span-2.,q.z-span-2.,2.*span+4.,2.*span+4.,BlueBlack,.95);
                rect(q.x-span,q.z-span,2.*span,2.*span,hue);
                if(full)word(FString::FromInt(site+1),q.x,q.z,16.,chosen||M->FieldBook.entry(site).seen()?Ink:White,true,.5);
                else rect(q.x-2.,q.z-2.,4.,4.,Ink);
            }
        }
