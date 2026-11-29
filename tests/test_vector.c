#include "vector.h"
#include <assert.h>
int main(void) {
    float a[]={1,-2,0,4}, b[]={2,3,-4,-4}, out[4], expected[]={3,1,-4,0};
    vector_add_scalar(out,a,b,4);
    assert(vector_equal(out,expected,4));
    out[0]=0; assert(!vector_equal(out,expected,4));
    float aa[]={1,2,3,4,-1,0,2,-3}, bb[]={4,3,2,1,2,5,-4,-1};
    float dots[3]={0,0,123};
    vector_dot_scalar(dots,aa,bb,2);
    assert(dots[0]==20 && dots[1]==-7 && dots[2]==123);
    vector_dot_scalar(dots,aa,bb,0);
    assert(dots[0]==20);
    float m[16]={2,1,0,3, 0,-1,2,4, 1,0,1,-2, 0,0,0,1};
    float vertices[8]={1,2,3,1,-2,0,4,1};
    float transformed[9]={0,0,0,0,0,0,0,0,123};
    float expected_transform[8]={7,8,2,1,-1,12,0,1};
    transform4_scalar(transformed,m,vertices,2);
    assert(vector_equal(transformed,expected_transform,8));
    assert(transformed[8]==123);
    transform4_scalar(transformed,m,vertices,0);
    assert(vector_equal(transformed,expected_transform,8));
    return 0;
}
