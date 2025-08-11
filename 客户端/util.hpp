#pragma once
 
namespace cloud {
    namespace fs = std::experimental::filesystem;

    //文件操作类
    class FileUtil { 
    public:
        FileUtil(const std::string& filename) :
            _filename(filename) {}//传入包含文件名的文件路径或者文件夹路径
        
        // 获取文件大小
        int64_t FileSize() {
            struct stat st;
            if (stat(_filename.c_str(), &st) < 0) {
                std::cerr << "get file FileSize failed" << std::endl;
                return -1;
            }
            return st.st_size;
        }

        // 获取文件最后修改时间
        time_t LastMtime() {
            struct stat st;
            if (stat(_filename.c_str(), &st) < 0) {
                std::cerr << "get file LastMtime failed" << std::endl;
                return -1;
            }
            return st.st_mtime;
        }

        // 获取文件最后访问时间
        time_t LastAtime() {
            struct stat st;
            if (stat(_filename.c_str(), &st) < 0) {
                std::cerr << "get file LastAtime failed" << std::endl;
                return -1;
            }
            return st.st_atime;
        }

        // 从文件路径中截取文件名
        std::string FileName() {
            size_t pos = _filename.find_last_of("/\\");
            if (pos == std::string::npos) {
                return _filename;
            }
            return _filename.substr(pos + 1);
            // return fs::path(_filename).filename().string();
        }

        // 从pos开始长度为len的文件内容写入到body
        bool GetContent(std::string& body, size_t pos, size_t len) {
            size_t fsize = this->FileSize();
            if (pos + len > fsize) {
                std::cerr << "GetContent file size overflow" << std::endl;
                return false;
            }
            std::ifstream ifs;
            ifs.open(_filename, std::ios::binary);
            if (!ifs.is_open()) {
                std::cerr << "GetContent open file failed" << std::endl;
                return false;
            }
            ifs.seekg(pos, std::ios::beg);
            body.resize(len);
            ifs.read(&body[0], len);

            if (!ifs.good()) {
                std::cerr << "GetContent file read falied" << std::endl;
                ifs.close();
                return false;
            }
            ifs.close();
            return true;
        }

        // 将文件所有内容写入到body
        bool GetContent(std::string& body) {
            return GetContent(body, 0, this->FileSize());
        }

        // 将body中的内容写入到文件中
        bool SetContent(const std::string& body) {
            std::ofstream ofs;
            ofs.open(_filename, std::ios::binary);
            if (!ofs.is_open()) {
                std::cerr << "SetContent file open failed" << std::endl;
                return false;
            }
            ofs.write(body.c_str(), body.size());
            if (!ofs.good()) {
                std::cerr << "SetContent file write failed" << std::endl;
                ofs.close();
                return false;
            }
            ofs.close();
            return true;
        }

        // 删除文件
        bool Remove() {
            if (!Exists()) {
                std::cerr << "Remove file not exists" << std::endl;
                return false;
            }
            remove(_filename.c_str());
            return true;
        }

        // 判断文件是否存在
        bool Exists() {
            return fs::exists(_filename);
        }

        // 根据路径创建文件夹
        bool CreateDirectory() {
            if (Exists()) {
                return true;
            }
            return fs::create_directories(_filename);
        }

        // 遍历文件夹内的非文件夹内容
        bool ScanDirectory(std::vector<std::string>& arry) {
            CreateDirectory();
            for (auto& it : fs::directory_iterator(_filename)) {
                if (fs::is_directory(it.path())) {
                    continue;
                }
                arry.push_back(fs::path(it).relative_path().string());
            }
            return true;
        }

    private:
        std::string _filename;// 文件路径
    };
}
