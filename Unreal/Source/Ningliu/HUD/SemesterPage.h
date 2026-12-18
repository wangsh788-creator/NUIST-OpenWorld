#pragma once
#include "CampusHUDFrame.h"

namespace NingliuUI {
class SemesterPage {
public:
    explicit SemesterPage(FFrame& frame)
        : canvas(frame), game(*frame.M), desk(game.Desk), term(game.Semester), now(game.AcademicTime()),
          x(frame.C - 648), y(frame.Y - 384) {}
    void draw();

private:
    FFrame& canvas;
    const ANingliuMode& game;
    const nl::desk::View& desk;
    const nl::term::Semester& term;
    const nl::term::Moment now;
    const double x, y;

    static constexpr uint32 paper = 0xf7f5ec, navy = 0x123445, text = 0x143442, muted = 0x516772,
                            green = 0x00665a, mint = 0x9cedcf, light = 0xe2eee6, grid = 0xcbd4cd,
                            coral = 0xb44326, ochre = 0xa2600f, gold = 0xffcd72;
    static FString u(const char* str) { return FString(UTF8_TO_TCHAR(str)); }
    static FString money(int cents);
    static FString time(int minute);
    static FString session(int course);
    void label(const FString& value, double left, double top, double size = 18, uint32 color = text,
               bool bold = false, double alignment = 0, double width = 0);
    void block(double left, double top, double width, double height, uint32 color, double opacity = 1);
    void rule(double left, double top, double width, uint32 color = grid);
    bool hit(int cmd, double left, double top, double width, double height);
    void action(int cmd, const FString& name, double left, double top, double width, double height = 46,
                bool primary = false);
    void heading(const FString& title, double left, double top);
    void paragraph(const FString& value, double left, double top, int columns);
    void header();
    void footer();
    void weekly();
    void courseList();
    void wallet();
    void skyline(double left, double top);
    void partTime();
    void friends();
    void results();
    void exam();
    void prompt();
    void letter();
};
} // namespace NingliuUI
