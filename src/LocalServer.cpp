//成员五负责
// 本地演示服务。仅监听本机，一次事件循环串行处理编辑，避免并发修改两个栈。
#include "LocalServer.h"
#include "Session.h"
#include <boost/asio.hpp>
#include <boost/beast.hpp>
#include <chrono>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <memory>
#include <stdexcept>
#include <string>

namespace weekend {
namespace {
namespace asio=boost::asio;
namespace beast=boost::beast;
namespace http=beast::http;
using tcp=asio::ip::tcp;
using Reply=http::response<http::string_body>;
using Request=http::request<http::string_body>;

struct Server {
    const POIRepository& repo;
    const AvlSpatialIndex& tree;
    const std::string host;
    std::map<std::string,std::unique_ptr<ItineraryEditor>> sessions;

    Reply respond(const Request& req) {
        Reply res{http::status::ok,11};
        res.keep_alive(false);
        res.set(http::field::cache_control,"no-store");
        res.set("X-Content-Type-Options","nosniff");
        res.set("X-Frame-Options","DENY");
        const std::string path(req.target());
        if (req[http::field::host]!=host) {
            res.result(http::status::forbidden);
        } else if(req.method()==http::verb::post && path=="/api/plan") {
            const std::string key(req["X-Weekend-Session"]);
            const std::string origin(req[http::field::origin]);
            if ((!origin.empty() && origin!="http://"+host) ||
                req[http::field::content_type]!="application/json" ||
                key.empty() || key.size()>80 || key.find_first_not_of(
                    "0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ-")!=std::string::npos) {
                res.result(http::status::forbidden);
            } else if (sessions.size()>=64 && !sessions.count(key)) {
                res.result(http::status::service_unavailable);
            } else {
                auto& editor=sessions[key];
                if(!editor) editor=std::make_unique<ItineraryEditor>(repo,tree);
                res.set(http::field::content_type,"application/json; charset=utf-8");
                res.body()=executeCommand(*editor,req.body());
            }
        } else if(req.method()==http::verb::get && path=="/api/places") {
            res.set(http::field::content_type,"application/json; charset=utf-8");
            res.body()=catalogJson(repo);
        } else {
            // 只提供明确列出的前端资源，不允许自行指定磁盘路径。
            static const std::map<std::string,std::string> types{
                {"/index.html","text/html; charset=utf-8"},{"/style.css","text/css; charset=utf-8"},
                {"/app.js","text/javascript; charset=utf-8"},{"/tianjin.jpg","image/jpeg"},
                {"/friends.jpg","image/jpeg"},{"/solo.jpg","image/jpeg"}};
            const std::string file=path=="/"?"/index.html":path;
            if(req.method()!=http::verb::get || !types.count(file)) res.result(http::status::not_found);
            else {
                std::ifstream input("frontend"+file,std::ios::binary);
                if(!input) res.result(http::status::not_found);
                else {
                    res.set(http::field::content_type,types.at(file));
                    res.body().assign(std::istreambuf_iterator<char>(input),{});
                }
            }
        }
        res.prepare_payload();
        return res;
    }
};

// 连接对象活到异步回调结束。单个空闲连接不会卡住其他图片的加载。
struct Connection:std::enable_shared_from_this<Connection> {
    beast::tcp_stream stream;
    Server& server;
    beast::flat_buffer buffer;
    http::request_parser<http::string_body> parser;
    Reply response;
    Connection(tcp::socket sock,Server& s):stream(std::move(sock)),server(s){}
    void start() {
        parser.body_limit(256*1024);
        stream.expires_after(std::chrono::seconds(15));
        http::async_read(stream,buffer,parser,[self=shared_from_this()](beast::error_code ec,std::size_t){
            if(ec) return;
            try { self->response=self->server.respond(self->parser.get()); }
            catch(const std::exception& e) {
                std::cerr<<e.what()<<'\n';
                self->response=Reply{http::status::internal_server_error,11};
                self->response.prepare_payload();
            }
            self->stream.expires_after(std::chrono::seconds(15));
            http::async_write(self->stream,self->response,[self](beast::error_code,std::size_t){
                beast::error_code ignored;
                self->stream.socket().shutdown(tcp::socket::shutdown_send,ignored);
            });
        });
    }
};
void acceptNext(tcp::acceptor& acceptor,Server& server) {
    acceptor.async_accept([&](beast::error_code ec,tcp::socket socket){
        if(ec) { std::cerr<<ec.message()<<'\n'; return; }
        std::make_shared<Connection>(std::move(socket),server)->start();
        acceptNext(acceptor,server);
    });
}
}
void serveLocal(const POIRepository& repo,const AvlSpatialIndex& tree,unsigned short port) {
    if(!std::ifstream("frontend/index.html")) throw std::runtime_error("请从项目根目录启动网页服务。");
    asio::io_context io;
    tcp::acceptor listener(io,{asio::ip::address_v4::loopback(),port});
    Server server{repo,tree,"127.0.0.1:"+std::to_string(port),{}};
    std::cerr<<"http://"<<server.host<<"/  (Ctrl+C to stop)"<<std::endl;
    acceptNext(listener,server);
    io.run();
}
} // namespace weekend
