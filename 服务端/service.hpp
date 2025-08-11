#pragma once 
#include "manager.hpp"
#include "httplib.h"

using namespace cloud_util;
using namespace httplib;

namespace cloud{
    //服务端业务模块
    class Service{
        public:
            //运行业务
            bool RunModule(){
                _server.Post("/upload", Upload);
                _server.Get("/upload", UploadPage);
                _server.Get("/listshow", ListShow);
                _server.Get("/", ListShow);
                _server.Get(cfg->GetDownloadPrefix() + "(.*)", Download);
                std::cout << "server begin listen" << std::endl;
                _server.listen(cfg->GetServerIp(), cfg->GetServerPort());
                return true;
            }
        protected:
            //时间戳转字符串
            static std::string TimeToString(time_t t){
                return std::ctime(&t);
            }

            //生成文件属性（用于判断文件是否相同）
            static std::string GetEtag(const BackupInfo& info){
                std::string etag = info.file_name;
                etag += "-";
                etag += std::to_string(info.fsize);
                etag += "-";
                etag += std::to_string(info.mtime);
                return etag;
            }
            
            //上传页面相应
            static void Upload(const Request& req, Response& rep){
                auto res = req.has_file("file");
                if(!res){
                    rep.status = 400;
                    std::cerr << "Upload file failed" << std::endl;
                    return;
                }

                const auto& file = req.get_file_value("file");

                std::string filename = cfg->GetBackDir() + file.filename;
                FileUtil fu(filename);
                try{
                    fu.SetContent(file.content);
                }catch(std::exception& e){
                    std::cerr << "Upload file SetContent failed" << std::endl;
                    std::cerr << e.what() << std::endl;
                    rep.status = 400;
                    return;
                }

                BackupInfo info(filename);
                _data->Insert(info);
                std::cout << "Upload file " << filename <<" success" << std::endl;
            }

            //显示文件列表
            static void ListShow(const Request& req, Response& rep){
                std::vector<BackupInfo> arry = _data->GetAll();
                std::stringstream table_ss;
                for(auto& val : arry){
                    table_ss << "<tr>";
                    table_ss << "<td><a href=\"" << val.url_path << "\">" << val.file_name << "</a></td>";
                    table_ss << "<td align=\"right\">" << TimeToString(val.mtime) << "</td>";
                    table_ss << "<td align=\"right\">" << val.fsize / 1024 << "k</td>";
                    table_ss << "</tr>";
                }

                // 读取模板文件
                std::ifstream fin("listshow.html");
                std::stringstream html_ss;
                html_ss << fin.rdbuf();
                std::string html = html_ss.str();

                // 替换占位符
                size_t pos = html.find("{{table_rows}}");
                if(pos != std::string::npos){
                    html.replace(pos, std::string("{{table_rows}}").length(), table_ss.str());
                }

                rep.body = html;
                rep.set_header("Content-Type", "text/html; charset=utf-8");
                rep.status = 200;
                return;
            }

            static void Download(const Request& req, Response& rep){
                BackupInfo info = _data->GetOneByUrl(req.path);
                if(info.pack_flag){// 解压文件
                    FileUtil fu(info.pack_path);
                    fu.UnCompress(info.real_path);
                    fu.Remove();
                    info.pack_flag = false;
                    _data->Update(info);
                }

                bool resend = false;// 断点续传判断
                if(req.has_header("If-Range")){// 检测下载是否中止
                    std::string old_etag = req.get_header_value("If-Range");
                    if(old_etag == GetEtag(info)){// 判断中断的文件是否为同一个文件
                        resend = true;
                    }
                }
                FileUtil fu(info.real_path);
                if(!resend){// 正常传输
                    std::string body = fu.GetContent();
                    rep.set_header("Accept-Ranges", "bytes");
                    rep.set_header("ETag", GetEtag(info));
                    rep.set_header("Content-Type", "application/octet-stream");
                    rep.status = 200;
                }else{// 断点续传
                    std::string body = fu.GetContent();
                    rep.set_header("Accept-Ranges", "bytes");
                    rep.set_header("ETag", GetEtag(info));
                    rep.status = 206;
                }
                std::cout << "Download " << info.real_path << " success" << std::endl;
            }

            //上传页面显示
            static void UploadPage(const Request& req, Response& rep){
                std::ifstream fin("upload.html");
                if(!fin.is_open()){
                    rep.status = 404;
                    rep.body = "upload.html not found";
                    return;
                }
                std::stringstream ss;
                ss << fin.rdbuf();
                rep.body = ss.str();
                rep.set_header("Content-Type", "text/html; charset=utf-8");
                rep.status = 200;
            }
        private:
            static Config* cfg; //配置句柄
            Server _server; //服务器实例
    };
    Config* Service::cfg = Config::GetInstance();
}
