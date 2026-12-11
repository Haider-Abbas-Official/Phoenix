#include "CatalogReader.h"
#include <string>
#include <vector>
#include <filesystem>
#include <vector>
#include <fstream>

using namespace std;
namespace fs = std::filesystem;

class JunkCleaner
{
	private:
    	
    	string formatSize(long long bytes) 
		{
		    double size = static_cast<double>(bytes); // Convert to double for decimal math
		    string unit = " B";
		
		    if (size >= 1024) {
		        size /= 1024;
		        unit = " KB";
		    }
		
		    if (size >= 1024) {
		        size /= 1024;
		        unit = " MB";
		    }
		
		    if (size >= 1024) {
		        size /= 1024;
		        unit = " GB";
		    }
		
		    stringstream stream;
		    stream << fixed << setprecision(2) << size << unit;
		    
		    return stream.str();
		}
    	
    	
    	long long calculateSize(vector<string> files)
		{
		    long long totalSize = 0;
		
		    for (string file : files) 
			{
		        try{
		            if (fs::exists(file)) 
		                totalSize += fs::file_size(file);
		        }
		        catch (...){continue;}  
		    }
		
		    return totalSize;
		}
    	
    	
    	vector<string> UserEnvironmentFriendly(const vector<string>& paths)
		{
		    vector<string> result;
		
		    const char* userProfile = getenv("USERPROFILE");
		
		    if (!userProfile)
		        return result;
		
		    string realUserPath = userProfile;
		
		    for (string path : paths)
		    {
		        size_t usersPos = path.find(R"(C:\Users\<USER>)");
		
		        if (usersPos != string::npos)
		        {
		            path.replace(
		                usersPos,
		                string(R"(C:\Users\<USER>)").length(),
		                realUserPath
		            );
		        }
		
		        result.push_back(path);
		    }
		
		    return result;
		}
    	
    	vector<string> P1;				//---Temporary Files & System Junk---
		vector<string> P2;				//---Browser & Internet Cache---
		vector<string> P3;				//---Graphics, Shader & Media Cache---
		vector<string> P4;				//---Application Cache & User Data Junk---
		
		
	public:
		
		
		
		long long bytes[4]{};
        vector<string> F1;				//---Temporary Files & System Junk---
		vector<string> F2;				//---Browser & Internet Cache---
		vector<string> F3;				//---Graphics, Shader & Media Cache---
		vector<string> F4;				//---Application Cache & User Data Junk---
		
		string s1;
		string s2;
		string s3;
		string s4;
		
		
		vector<string> PathScanner(vector<string> paths) 
		{

		    vector<string> Files;
		
		    for (string path : paths) 
			{
		        try {
		
		            if (!fs::exists(path)) 
		                continue;
		
		            for (const auto& entry : fs::recursive_directory_iterator(path)) 
					{
		                try {
		                	if (entry.is_regular_file()) 
						        Files.push_back(entry.path().string());
						}
						
		                catch (...){continue;}       
		            }
		
		        }
		        
		        catch (...){continue;}
		    }
		
		    return Files;
		}
	    
	    
    	int deleteFiles(const vector<string> &files)
    {
        int removed=0;
        for (const auto &file : files) {
            std::error_code error;
            if (fs::is_regular_file(file,error) && fs::remove(file,error)) ++removed;
        }
        return removed;
    }

    bool pathsLoaded = false;
    void loadPaths(const string &file)
    {
        vector<string>* groups[] = {&P1,&P2,&P3,&P4};
        pathsLoaded = readCatalog(QString::fromStdString(file), "SELECT category,path FROM paths ORDER BY rowid",
            [&](const QSqlQuery &row){
                const int group = row.value(0).toInt();
                if(group >= 1 && group <= 4) groups[group-1]->push_back(row.value(1).toString().toStdString());
            });
    }

    void loadFiles()
		{
			P1 = UserEnvironmentFriendly(P1);
			P2 = UserEnvironmentFriendly(P2);
			P3 = UserEnvironmentFriendly(P3);
			P4 = UserEnvironmentFriendly(P4);
			
			F1 = PathScanner(P1);
			F2 = PathScanner(P2);
			F3 = PathScanner(P3);
			F4 = PathScanner(P4);
		}
			
		void loadSizes()
		{
			bytes[0] = calculateSize(F1);
            s1 = formatSize(bytes[0]);
			bytes[1] = calculateSize(F2);
            s2 = formatSize(bytes[1]);
			bytes[2] = calculateSize(F3);
            s3 = formatSize(bytes[2]);
			bytes[3] = calculateSize(F4);
            s4 = formatSize(bytes[3]);
		}
    	
    	
};