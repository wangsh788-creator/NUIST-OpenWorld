// Uses CampusHUD's virtual canvas, text measurement, palette and hit testing.
    if(page==ENLPage::Help){
        using Symbol=nl::handbook::Icon;
        constexpr uint32 deepSea=0x061b28,surface=0x0d2939,paper=0x112f40,edge=0x315263;
        constexpr uint32 mint=0x7de4cb,pearl=0xe6f1f0,dim=0x94b6bf,honey=0xffc575;
        constexpr uint32 tones[]={mint,0xffc798,0x90cfff,0xb4df98,0xc5baff};
        constexpr int chapters=nl::handbook::count;
        const int chapter=nl::handbook::clampPage(M->PageChoice);
        const auto& book=nl::handbook::guide[chapter];
        const auto& context=nl::handbook::tip(M->Handbook.focus);
        const bool relevant=chapter==context.page;
        const double width=std::min(W-78.,1494.),height=std::min(H-48.,938.);
        const double x=C-width*.5,y=Y-height*.5,rightEdge=x+width,bottom=y+height;
        const double accentHeight=60.,tabY=y+68.,tabH=55.;
        const double topicWidth=(width-4.*10.)/chapters,cardW=(width-32.)/3.;
        const double cardY=y+231.,cardH=height-300.;
        const double gap=(cardH-accentHeight-8.)/nl::handbook::rows;
        auto glyph=[&](Symbol symbol,double mx,double my,double size,uint32 paint){
            const double k=size/32.;
            auto dash=[&](double u,double v,double a,double b,double pen=2.1){
                line(mx+k*u,my+k*v,mx+k*a,my+k*b,paint,k*pen);
            };
            auto dot=[&](double u,double v,double a=3.,double b=3.){
                rect(mx+(u-a*.5)*k,my+(v-b*.5)*k,a*k,b*k,paint);
            };
            auto hoop=[&](double u,double v,double radius,double start=0.,double finish=1.,double pen=2.1){
                const int n=std::max(6,int(22.*(finish-start)));
                double prevU=u+std::cos(start*nl::tau)*radius,prevV=v+std::sin(start*nl::tau)*radius;
                for(int j=1;j<=n;++j){
                    const double angle=nl::tau*(start+(finish-start)*j/n);
                    const double a=u+std::cos(angle)*radius,b=v+std::sin(angle)*radius;
                    dash(prevU,prevV,a,b,pen);prevU=a;prevV=b;
                }
            };
            auto frame=[&](double u,double v,double a,double b){
                dash(u,v,a,v);dash(a,v,a,b);dash(a,b,u,b);dash(u,b,u,v);
            };
            switch(symbol){
            case Symbol::Letter:
                frame(-14,-9,14,11);dash(-14,-9,0,2);dash(0,2,14,-9);
                dash(-14,11,-4,-1);dash(14,11,4,-1);break;
            case Symbol::Paper:
                frame(-13,-13,8,12);frame(-9,-8,-2,-1);dash(2,-8,4,-8);dash(2,-3,4,-3);
                dash(-9,4,4,4);dash(-9,8,4,8);dash(9,-7,13,-7);dash(13,-7,13,8);
                hoop(10.5,8,2.5,0.,.5);break;
            case Symbol::Bed:
                dash(-14,-12,-14,12);dash(14,-3,14,12);dash(-14,6,14,6);
                frame(-14,0,14,5);frame(-11,-6,-3,0);frame(-3,-4,14,0);break;
            case Symbol::Meal:
                dash(-14,-2,14,-2);hoop(0,-2,13.,0.,.5);dash(-6,12,6,12);
                for(int j:{-7,0,7}){dash(j,-6,j+1,-9);dash(j+1,-9,j,-13);}break;
            case Symbol::Vault:
                hoop(-3,-11,3.);dash(-12,-1,-6,-6);dash(-6,-6,1,-5);dash(1,-5,6,3);
                dash(1,-5,-1,1,3.);dash(-1,1,-8,6);dash(-8,6,-13,5);
                dash(-1,1,1,7);dash(1,7,-4,12);frame(6,3,13,13);break;
            case Symbol::Walk:
                hoop(2.,-11.,3.);dash(-10,-1,-3,-6);dash(-3,-6,2,-5);dash(2,-5,6,0);dash(6,0,12,0);
                dash(2,-5,-2,3,3.);dash(-2,3,-8,12);dash(-2,3,6,6);dash(6,6,8,14);break;
            case Symbol::Map:
                for(int a:{-12,10}){
                    dash(-13,a+3,-4,a);dash(-4,a,4,a+3);dash(4,a+3,13,a);
                }
                for(int a:{-13,-4,4,13}){const int offset=a==-13||a==4?3:0;dash(a,-12+offset,a,10+offset);}
                break;
            case Symbol::Tools:
                for(int j=0;j<3;++j){
                    const double v=-9.+9.*j,u=j==1?-6.:j?2.:6.;
                    dash(-13,v,u-3,v);dash(u+3,v,13,v);hoop(u,v,3.);
                }break;
            case Symbol::People:
                hoop(-5,-5,5.);hoop(7,-6,3.7);
                hoop(-5,11,9.,.5,1.);hoop(7,9,7.,.69,1.);dash(-14,11,4,11);dash(8,9,14,9);break;
            case Symbol::Camera:
                frame(-14,-8,14,11);hoop(0,1,5.8);dash(-7,-8,-4,-12);dash(-4,-12,4,-12);
                dash(4,-12,7,-8);dot(10,-4,3,2);break;
            case Symbol::Bag:
                frame(-10,-9,10,13);hoop(0,-9,5,.5,1.);frame(-6,1,6,9);dash(-6,-4,6,-4);
                dash(-14,0,-14,10);dash(14,0,14,10);break;
            case Symbol::Train:
                frame(-11,-13,11,8);frame(-7,-9,7,-2);dot(-6,3);dot(6,3);dash(-4,8,-10,14);dash(4,8,10,14);break;
            case Symbol::Bus:
                frame(-11,-12,11,10);dash(-11,-6,11,-6);dash(-11,2,11,2);dot(-6,6);dot(6,6);
                for(int side:{-1,1}){dot(side*7,12,4,4);dot(side*14,-2,2,6);}break;
            case Symbol::Bike:
                hoop(-9,7,5.);hoop(9,7,5.);dash(-9,7,-4,-3);dash(-4,-3,1,7);dash(1,7,-9,7);
                dash(-4,-3,7,-3);dash(7,-3,1,7);dash(9,7,6,-10);dash(6,-10,11,-10);dash(-8,-6,-3,-6);break;
            case Symbol::School:
                dash(-14,-4,0,-13);dash(0,-13,14,-4);dash(-14,-4,14,-4);
                for(int a:{-10,-4,4,10})dash(a,-1,a,9);dash(-14,12,14,12);dot(0,-8,2,2);break;
            case Symbol::Cloud:
                hoop(6,-6,5.,.53,1.24);dash(6,-15,6,-13);dash(13,-13,11,-11);dash(15,-6,13,-6);
                hoop(-9,5,5.,.25,.75);hoop(-2,1,7.,.51,1.);hoop(7,6,4.,.68,1.25);dash(-9,10,7,10);break;
            case Symbol::Gauge:
                hoop(0,0,13.);dot(0,0,3,3);dash(-6,6,7,-7);
                for(int j=0;j<8;++j){
                    const auto a=nl::tau*j/8.;dash(9.6*std::cos(a),9.6*std::sin(a),13.*std::cos(a),13.*std::sin(a),1.6);
                }break;
            case Symbol::Ball:
                hoop(0,0,13);dash(-13,0,13,0);dash(0,-13,0,13);
                hoop(-16,0,11.,-.15,.15);hoop(16,0,11.,.35,.65);break;
            case Symbol::Football:
                hoop(0,0,13.);
                for(int j=0;j<5;++j){
                    const double a=nl::tau*(j*.2-.25),b=a+nl::tau*.2;
                    dash(6.*std::cos(a),6.*std::sin(a),6.*std::cos(b),6.*std::sin(b));
                    dash(6.*std::cos(a),6.*std::sin(a),13.*std::cos(a),13.*std::sin(a),1.7);
                }break;
            case Symbol::Track:
                hoop(0,2,11.5);dash(0,-10,0,-14);dash(-5,-14,5,-14);
                dash(9,-7,12,-10);dash(0,2,6,-4);dot(0,2);break;
            case Symbol::Flight:
                dash(-14,-1,14,-13);dash(14,-13,6,14);dash(6,14,-1,6);dash(-1,6,-6,11);
                dash(-6,11,-6,3);dash(-6,3,-14,-1);dash(-6,3,14,-13);break;
            }
        };

        rect(0.,0.,W,H,deepSea,.988);
        // Two understated map paths form the masthead, leaving the controls clear.
        const double head=y+27.;
        const double sx=x+380.,ex=rightEdge-388.;
        line(sx,head+5.,sx+81.,head+5.,edge,2.);
        line(sx+81.,head+5.,sx+113.,head-8.,edge,2.);
        line(sx+113.,head-8.,ex-38.,head-8.,edge,2.);
        line(ex-38.,head-8.,ex-7.,head+5.,edge,2.);
        for(int j=0;j<4;++j){
            const double dx=sx+113.+(ex-sx-151.)*j/3.;
            rect(dx-3.,head-11.,6.,6.,edge);rect(dx-1.,head-9.,2.,2.,dim);
        }
        rect(x,head-18.,48.,36.,mint);
        word(TEXT("F1"),x+24.,head,19.,Ink,true,.5);
        word(TEXT("操作手册"),x+64.,head-1.,35.,Ivory,true);
        word(TEXT("宁六路 219 号"),x+237.,head+1.,18.,dim);
        const double closeX=rightEdge-166.;
        const bool closing=zone(21,closeX,y+2.,166.,50.);
        rect(closeX,y+2.,166.,50.,closing?Ivory:paper);
        word(TEXT("返回"),closeX+23.,head,20.,closing?Ink:Ivory,true);
        word(TEXT("Esc"),rightEdge-20.,head,17.,closing?Ink:mint,true,1.);
        const auto status=M->Handbook.from==ENLPage::Profile?TEXT("登记中"):
            !M->bGameStarted?TEXT("首页"):roam?TEXT("漫游暂停"):TEXT("旅程暂停");
        word(status,closeX-129.,head,18.,dim,true,1.);
        word(FString::Printf(TEXT("%02d  /  %02d"),chapter+1,chapters),closeX-24.,head,19.,pearl,true,1.);

        for(int i=0;i<chapters;++i){
            const double u=x+i*(topicWidth+10.);
            const bool selected=i==chapter,hot=zone(91+i,u,tabY,topicWidth,tabH);
            const auto tone=tones[i];
            const uint32 face=selected?tone:hot?edge:surface;
            rect(u,tabY,topicWidth,tabH,face);
            if(!selected)rect(u,tabY+tabH-2.,topicWidth,2.,tone,hot?1.:.32);
            rect(u+16.,tabY+13.,29.,29.,selected?Ink:edge);
            word(FString::FromInt(i+1),u+30.5,tabY+27.,17.,selected?tone:Ivory,true,.5);
            word(UTF8_TO_TCHAR(nl::handbook::guide[i].tab),u+59.,tabY+27.,21.,selected?Ink:pearl,true,0.,1.,false,topicWidth-111.);
            if(i==context.page){
                const double tx=u+topicWidth-24.,ty=tabY+27.;
                const uint32 clue=selected?Ink:honey;
                line(tx,ty-7.,tx+7.,ty,clue,2.);line(tx+7.,ty,tx,ty+7.,clue,2.);
                line(tx,ty+7.,tx-7.,ty,clue,2.);line(tx-7.,ty,tx,ty-7.,clue,2.);
                rect(tx-1.5,ty-1.5,3.,3.,clue);
            }
        }

        const double by=y+137.,mid=by+40.;
        rect(x,by,width,80.,0x143442);
        rect(x,by,5.,80.,honey);
        using Topic=nl::handbook::Focus;
        auto tipIcon=nl::handbook::guide[context.page].columns[context.column].icon;
        switch(M->Handbook.focus){
        case Topic::Pitch:tipIcon=Symbol::Football;break;
        case Topic::Letter:case Topic::Continue:case Topic::AfterPhoto:case Topic::Report:tipIcon=Symbol::Letter;break;
        case Topic::Proof:case Topic::Edit:case Topic::Deliver:case Topic::Finished:case Topic::Finale:tipIcon=Symbol::Paper;break;
        case Topic::Dorm:case Topic::Bunk:case Topic::Lights:tipIcon=Symbol::Bed;break;
        case Topic::Table:case Topic::Meal:tipIcon=Symbol::Meal;break;
        case Topic::Vault:case Topic::Climb:tipIcon=Symbol::Vault;break;
        default:break;
        }
        glyph(tipIcon,x+42.,mid,36.,honey);
        word(UTF8_TO_TCHAR(context.place),x+80.,mid,22.,honey,true,0.,1.,false,176.);
        line(x+267.,mid-17.,x+267.,mid+17.,dim,1.,.45);
        word(UTF8_TO_TCHAR(context.line),x+293.,mid,19.,pearl,false,0.,1.,false,width-505.);
        if(!relevant){
            const bool hot=zone(97,rightEdge-184.,mid-23.,165.,46.);
            rect(rightEdge-184.,mid-23.,165.,46.,hot?honey:Ink);
            word(TEXT("定位此项"),rightEdge-172.,mid,17.,hot?Ink:honey,true);
            word(TEXT("Home"),rightEdge-32.,mid,16.,hot?Ink:dim,true,1.);
        }else{
            word(TEXT("当前场景"),rightEdge-24.,mid,17.,honey,true,1.);
        }

        for(int col=0;col<nl::handbook::groups;++col){
            const double u=x+(cardW+16.)*col;
            const auto& section=book.columns[col];
            const bool focus=relevant&&context.column==col;
            const uint32 tone=focus?honey:tones[chapter];
            rect(u,cardY,cardW,cardH,surface);
            rect(u,cardY,cardW,accentHeight,paper);
            glyph(section.icon,u+35.,cardY+29.,32.,tone);
            word(UTF8_TO_TCHAR(section.title),u+66.,cardY+29.,23.,Ivory,true,0.,1.,false,cardW-98.);
            if(focus)rect(u+cardW-34.,cardY+26.,8.,8.,honey);
            for(int i=0;i<nl::handbook::rows;++i){
                const double v=cardY+accentHeight+4.+gap*(i+.5);
                const bool here=focus&&context.row==i;
                const auto& row=section.items[i];
                const double capW=std::min(129.,cardW*.288),capH=std::min(33.,gap-9.);
                if(here){
                    rect(u,v-gap*.5,cardW,gap,0x493b2c);
                    rect(u,v-gap*.5,4.,gap,honey);
                }else if(i%2)rect(u,v-gap*.5,cardW,gap,White,.022);
                rect(u+15.,v-capH*.5+2.,capW,capH,here?0x966d37:Ink);
                rect(u+15.,v-capH*.5,capW,capH,here?honey:0x1c4154);
                rect(u+15.,v-capH*.5,capW,1.,here?Ivory:0x507082,.72);
                word(UTF8_TO_TCHAR(row.key),u+15.+capW*.5,v-.5,17.,here?Ink:pearl,true,.5,1.,false,capW-8.);
                word(UTF8_TO_TCHAR(row.text),u+capW+31.,v,19.,here?honey:Ivory,here,0.,1.,false,cardW-capW-44.);
            }
        }

        const double fy=bottom-23.;
        auto flip=[&](bool previous){
            const double u=previous?x:rightEdge-165.;
            const bool hot=zone(previous?96:90,u,fy-23.,165.,46.);
            rect(u,fy-23.,165.,46.,hot?tones[chapter]:paper);
            const double end=u+(previous?18.:147.),base=end+(previous?8.:-8.);
            const auto shade=hot?Ink:pearl;
            line(base,fy-8.,end,fy,shade,2.4);line(end,fy,base,fy+8.,shade,2.4);
            word(previous?TEXT("上一页"):TEXT("下一页"),u+(previous?45.:120.),fy,18.,shade,true,previous?0.:1.);
            word(previous?TEXT("A"):TEXT("D"),u+(previous?142.:23.),fy,17.,hot?Ink:dim,true,.5);
        };
        flip(true);flip(false);
        word(TEXT("滚轮、方向键或 Tab 翻页        1 – 5 切换主题        Home 定位当前场景        F1 或右键返回"),
             C,fy,17.,Pale,false,.5,1.,false,width-360.);
        return;
    }
