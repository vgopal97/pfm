#include<iostream>
#include<vector>
#include<string>
#include<unordered_map>
#include<fcntl.h>
#include<sys/ioctl.h>
#include<unistd.h>
#include<fstream>
#include "pfm_user.h"
#include "../pfm_ioctl/pfm_ioctl.h"

std::unordered_map<std::string, int> cmd_map= {
	{"-awf", ADD_WEBSITE_FILTER},
	{"-diwf", DISPLAY_WEBSITE_FILTERS},
	{"-dwf", DELETE_WEBSITE_FILTER},
	{"-rwf", RESET_WEBSITE_FILTERS},
};

int main(int argc, char*  argv[])
{
	/* Parse the commandline arguments passed */
	if(argc < 2)
	{
		std::cout<<"No arguments passed"<<std::endl;
		return -1;
	}

	int cmd = -1;

	if(cmd_map.find(std::string(argv[1])) != cmd_map.end())
	{
		cmd = cmd_map[std::string(argv[1])];
	}
	else
	{
		std::cout<<"Invalid argument passed"<<std::endl;
	}

	switch(cmd)
	{
		case ADD_WEBSITE_FILTER:
			if(argc < 3)
			{
				std::cout<<"Website to be filtered out is not shared"<<std::endl;
			}
			else
			{
				website_filter filter = {
					.website = argv[2],
					.str_len = strlen(argv[2]),
					.next = NULL,
				};
				int fd;
				fd = open(PFM_DEV, O_RDWR);
				if(fd < 0)
				{
					std::cout<<"Cannot open the device file: "<<PFM_DEV<<std::endl;
					return 0;
				}

				ioctl(fd, ADD_WEBSITE_FILTER, (website_filter*) &filter);
				close(fd);

				std::cout<<"Added the website filter "<<argv[2]<<std::endl;
			}
			break;
		case DELETE_WEBSITE_FILTER:
			if(argc < 3)
			{
				std::cout<<"Website to be deleted is not shared"<<std::endl;
			}
			else
			{
				website_filter filter = {
					.website = argv[2],
					.str_len = strlen(argv[2]),
					.next = NULL,
				};
				int fd = open(PFM_DEV, O_RDWR);
				if(fd < 0)
				{
					std::cout<<"Cannot open the device file: "<<PFM_DEV<<std::endl;
					return 0;
				}

				ioctl(fd, DELETE_WEBSITE_FILTER, &filter);
				close(fd);

				std::cout<<"Deleted the website Filter"<<std::endl;
			}
			break;
		case DISPLAY_WEBSITE_FILTERS:
			if(argc == 2)
			{
				std::string filter;
				std::ifstream read_filters(SYSFS_DISPLAY_FILTER);
				std::cout<<"Filters Intsalled:"<<std::endl;
				while(getline(read_filters, filter))
				{
					std::cout<<filter<<std::endl;
				}

				read_filters.close();
			}
			else
			{
				std::cout<<"Inavlid arguments passed!"<<std::endl;
			}
			break;
		case RESET_WEBSITE_FILTERS:
			{
				int fd = open(PFM_DEV, O_RDWR);
		        	int reset = 1;
				if(fd < 0)
				{
					std::cout<<"Cannot open the device file: "<<PFM_DEV<<std::endl;
					return 0;
				}
				ioctl(fd, RESET_WEBSITE_FILTERS, &reset);
				close(fd);
				std::cout<<"Website Filters are all reset"<<std::endl;
				break;
			}
		default:
			std::cout<<"Invalid command line argument passed"<<std::endl;
			break;
	}

	return 0;
}


