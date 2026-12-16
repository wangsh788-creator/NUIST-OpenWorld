// Play only, after TrackHUD.inl. Keep the central interaction hint intact.
if(M->bGuide&&M->Sim->posture.active()){
    const auto& gesture=M->Sim->posture;
    const int id=gesture.goal()?gesture.goal():gesture.mode();
    const bool stuck=gesture.blocked();
    const double x=W-margin-279.,y=H-91.;
    rect(x,y,279.,50.,BlueBlack,.89);
    rect(x,y,4.,50.,stuck?Sun:Ice);
    if(stuck){
        word(TEXT("头顶受限，先往外退"),x+139.,y+24.,18.,Amber,true,.5,1.,false,254.);
    }else{
        const FString title=gesture.goal()?UTF8_TO_TCHAR(nl::postureLabel(id).title):TEXT("起身中");
        word(title,x+16.,y+24.,18.,Ice,true,0.,1.,false,74.);
        word(TEXT("空格收起  ·  中键动作"),x+263.,y+24.,16.,Ivory,true,1.,1.,false,172.);
    }
    if(!gesture.settled())rect(x,y+47.,279.*gesture.alpha(),3.,Sun,.88);
}
