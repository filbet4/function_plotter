#define _CRT_SECURE_NO_WARNINGS 
#define _USE_MATH_DEFINES 
#include <cmath> 
#include <wx/dc.h>
#include <memory>
#include <wx/string.h>   
#include <wx/colour.h>   
#include <wx/pen.h>      

#include "ChartClass.h"
#include "vecmat.h"
#include "ConfigClass.h"


ChartClass::ChartClass(std::shared_ptr<ConfigClass> c)
{
    cfg = std::move(c);
    x_step = 200;
}

void ChartClass::Set_Range()
{
    double xmin = 9999.9, xmax = -9999.9, ymin = 9999.9, ymax = -9999.9;
    double x, y, step;
    int i;

    xmin = cfg->Get_x_start();
    xmax = cfg->Get_x_stop();

    step = (cfg->Get_x_stop() - cfg->Get_x_start()) / (double)x_step;
    x = cfg->Get_x_start();

    for (i = 0; i <= x_step; i++)
    {
        y = GetFunctionValue(x);
        if (y > ymax) ymax = y;
        if (y < ymin) ymin = y;
        x = x + step;
    }

    y_min = ymin;
    y_max = ymax;
    x_min = xmin;
    x_max = xmax;
}

double ChartClass::GetFunctionValue(double x)
{
    if (cfg->Get_F_type() == 0) return x + sin(4.0 * x);
    if (cfg->Get_F_type() == 1) return x * x;
    if (cfg->Get_F_type() == 2) return 0.5 * exp(4.0 * x - 3.0 * x * x);

    return 0.0;
}

double ChartClass::Get_Y_min()
{
    Set_Range();
    return y_min;
}

double ChartClass::Get_Y_max()
{
    Set_Range();
    return y_max;
}


Matrix ChartClass::SetTranslate(double dx, double dy)
{
    Matrix M;
    M.data[0][0] = 1.0; M.data[0][1] = 0.0; M.data[0][2] = dx;
    M.data[1][0] = 0.0; M.data[1][1] = 1.0; M.data[1][2] = dy;
    M.data[2][0] = 0.0; M.data[2][1] = 0.0; M.data[2][2] = 1.0;
    return M;
}

Matrix ChartClass::SetScale(double sx, double sy)
{
    Matrix M;
    M.data[0][0] = sx;  M.data[0][1] = 0.0; M.data[0][2] = 0.0;
    M.data[1][0] = 0.0; M.data[1][1] = sy;  M.data[1][2] = 0.0;
    M.data[2][0] = 0.0; M.data[2][1] = 0.0; M.data[2][2] = 1.0;
    return M;
}

Matrix ChartClass::SetRotate(double alpha)
{
    Matrix M;
    double rad = alpha * M_PI / 180.0;
    double c = cos(rad);
    double s = sin(rad);

    M.data[0][0] = c;   M.data[0][1] = -s;  M.data[0][2] = 0.0;
    M.data[1][0] = s;   M.data[1][1] = c;   M.data[1][2] = 0.0;
    M.data[2][0] = 0.0; M.data[2][1] = 0.0; M.data[2][2] = 1.0;
    return M;
}


void ChartClass::DrawTickAndLabel(wxDC* dc, Matrix M_final, double x_world, double y_world, double alpha, bool is_x_axis)
{
    Vector T_world;
    T_world.Set(x_world, y_world);
    Vector T_screen = M_final * T_world;
    int Tx = static_cast<int>(T_screen.GetX());
    int Ty = static_cast<int>(T_screen.GetY());

    int tick_size = 5;

    if (is_x_axis) {
        dc->DrawLine(Tx, Ty - tick_size, Tx, Ty + tick_size);
    }
    else {
        dc->DrawLine(Tx - tick_size, Ty, Tx + tick_size, Ty);
    }

    wxString label = wxString::Format(wxT("%.2f"), is_x_axis ? x_world : y_world);

    dc->DrawRotatedText(label, Tx + 5, Ty + 5, alpha);
}


void ChartClass::Draw(wxDC* dc, int w, int h)
{
    double X0 = cfg->Get_x0();
    double Y0 = cfg->Get_y0();
    double X1 = cfg->Get_x1();
    double Y1 = cfg->Get_y1();

    double X_start = cfg->Get_x_start();
    double X_stop = cfg->Get_x_stop();

    double alpha = cfg->Get_Alpha();
    double dX = cfg->Get_dX();
    double dY = cfg->Get_dY();
    bool ScreenRotate = cfg->RotateScreenCenter();

    double sx = (double)w / (X1 - X0);
    double sy = (double)h / (Y1 - Y0);

    Matrix M_window = SetTranslate(-X0, -Y1);
    M_window = SetScale(sx, -sy) * M_window;

    double P_rot_x, P_rot_y;
    if (ScreenRotate) {
        P_rot_x = w / 2.0;
        P_rot_y = h / 2.0;
    }
    else {
        Vector P_world_center;
        P_world_center.Set((X0 + X1) / 2.0, (Y0 + Y1) / 2.0);
        Vector P_screen_center = M_window * P_world_center;
        P_rot_x = P_screen_center.GetX();
        P_rot_y = P_screen_center.GetY();
    }

    Matrix M_final = SetTranslate(dX, dY) * SetTranslate(P_rot_x, P_rot_y) * SetRotate(alpha) * SetTranslate(-P_rot_x, -P_rot_y) * M_window;

    dc->SetBackground(*wxWHITE_BRUSH);
    dc->Clear();
    dc->SetClippingRegion(0, 0, w, h);

    wxPen greenPen(wxColour(0, 128, 0), 2);  
    wxPen blackPen(wxColour(0, 0, 0), 2);    

    dc->SetPen(blackPen);

    if (X0 <= 0 && X1 >= 0)
    {
        Vector Y_top; Y_top.Set(0.0, Y1);  
        Vector Y_bot; Y_bot.Set(0.0, Y0);  

        Vector Scr_Y_top = M_final * Y_top;
        Vector Scr_Y_bot = M_final * Y_bot;
        dc->DrawLine((int)Scr_Y_top.GetX(), (int)Scr_Y_top.GetY(), (int)Scr_Y_bot.GetX(), (int)Scr_Y_bot.GetY());

        dc->DrawText("Y", (int)Scr_Y_top.GetX() + 5, (int)Scr_Y_top.GetY() + 5);
    }

    if (Y0 <= 0 && Y1 >= 0)
    {
        Vector X_left;  X_left.Set(X0, 0.0);   
        Vector X_right; X_right.Set(X1, 0.0);  
        Vector Scr_X_left = M_final * X_left;
        Vector Scr_X_right = M_final * X_right;
        dc->DrawLine((int)Scr_X_left.GetX(), (int)Scr_X_left.GetY(), (int)Scr_X_right.GetX(), (int)Scr_X_right.GetY());

        dc->DrawText("X", (int)Scr_X_right.GetX() - 15, (int)Scr_X_right.GetY() - 20);
    }

    dc->SetPen(greenPen);

    double step = (X_stop - X_start) / (double)x_step;
    Vector P_prev_world, P_curr_world;

    P_prev_world.Set(X_start, GetFunctionValue(X_start));  
    Vector P_prev_screen = M_final * P_prev_world;

    for (int i = 1; i <= x_step; i++) {
        double x_val = X_start + i * step;
        P_curr_world.Set(x_val, GetFunctionValue(x_val));  
        Vector P_curr_screen = M_final * P_curr_world;

        dc->DrawLine((int)P_prev_screen.GetX(), (int)P_prev_screen.GetY(),
            (int)P_curr_screen.GetX(), (int)P_curr_screen.GetY());

        P_prev_screen = P_curr_screen;
    }



    dc->DestroyClippingRegion();
}