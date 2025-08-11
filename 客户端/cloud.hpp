#pragma once

namespace cloud {
#define SERVER_IP "192.168.182.128"
#define SERVER_PORT 8080

	class Backup {
	public:
		Backup(const string& back_dir, const string& back_file) :
			_back_dir(back_dir),
			_data(DataManager(back_file))
		{}

		//生成文件属性（用于上传时判断）
		string GetFileIdentifier(const string& filename) {
			FileUtil fu(filename);
			stringstream ss;
			ss <<  fu.FileName() << "-" << fu.FileSize() << "-" << fu.LastMtime();
			return ss.str();
		}

		//将本地的文件上传到服务器上
		bool UpLoad(const std::string& filename) {
			FileUtil fu(filename);
			std::string body;
			if (!fu.GetContent(body)) {
				std::cerr << "Failed to read file: " << filename << std::endl;
				return false;
			}

			httplib::Client client(SERVER_IP, SERVER_PORT);
			httplib::MultipartFormData item;
			item.content = body;
			item.filename = fu.FileName();
			item.name = "file";
			item.content_type = "application/octet-stream";
			httplib::MultipartFormDataItems items = { item };

			auto res = client.Post("/upload", items);

			if (!res || res->status != 200) {
				std::cout << res->status << endl;
				std::cerr << "Upload failed: " << (res ? res->body : "Unknown error") << std::endl;
				return false;
			}
			std::cout << "Upload success: " << filename << std::endl;
			return true;
		}

		//检查文件是否需要上传
		bool NeedUpload(const string& filename) {
			string id;
			if (_data.GetStatusByKey(filename, id)) {
				string newid = GetFileIdentifier(filename);
				if (newid == id) {
					return false;
				}
			}

			FileUtil fu(filename);
			if (time(NULL) - fu.LastMtime() < 5) { //判断文件上次修改时间是否大于5秒
				return false;
			}
			return true;
		}

		// 业务主要运行模块
		bool RunModule() {
			FileUtil fu(_back_dir);
			vector<string> file_lists;
			while(1){
				fu.ScanDirectory(file_lists);
				for (auto& file : file_lists) {
					if (!NeedUpload(file)) {
						continue;
					}
					else {
						if (UpLoad(file)) {
							_data.Insert(file, GetFileIdentifier(file)); //上传成功之后更新本地文件
						}
					}
				}
				file_lists.clear();
				Sleep(1000);
			}
		}

	private:
		string _back_dir; //备份检测路径
		DataManager _data; //数据管理类
	};
}