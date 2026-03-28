#include "application.h"

int main()
{
	if (!Init())
		return 1;

	Run();

	Exit();
}