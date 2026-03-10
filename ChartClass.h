#ifndef __ChartClass__
#define __ChartClass__

#include <memory>
#include "ConfigClass.h"
#include "vecmat.h"  

class ChartClass
{
private:
    std::shared_ptr<ConfigClass> cfg;
    int x_step;          
    double x_min, x_max;  
    double y_min, y_max;  
    double GetFunctionValue(double x);  

     
    Matrix SetTranslate(double dx, double dy);
    Matrix SetScale(double sx, double sy);
    Matrix SetRotate(double alpha);

    void DrawTickAndLabel(wxDC* dc, Matrix M_final, double x_world, double y_world, double alpha, bool is_x_axis);

public:
    ChartClass(std::shared_ptr<ConfigClass> c);
    void Set_Range();
    double Get_Y_min();
    double Get_Y_max();
    void Draw(wxDC* dc, int w, int h);   
};

#endif