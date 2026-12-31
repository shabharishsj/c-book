#include <stdio.h>
static int area(int w,int h) {
  int a=w*h;
      return a ; }

int main( void )
{
	int w=3,h=4;
	if(w<h) printf("%d x %d is %d, and this line is really much longer than it should be\n",w,h,area(w,h));
	return 0;
}
