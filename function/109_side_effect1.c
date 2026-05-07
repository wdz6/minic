int g = -1;

int inc()
{
	g = g + 1;

	return g;
}

int main()
{
	int ret = 0;
	int g = 0;

	if(inc() == 0 && g == 0) {
		ret = ret + 1;
	}

	// ret = 1
	// global g = 0

	if(inc() == 0 && g != 0) {
		ret = ret + 1;
	}

	// ret = 1
	// global g = 1

	if( g == 0 || inc() != 0) {
		ret = ret + 1;
	}

	// ret = 2
	// global g = 1

	return inc() + ret;
}
