#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include <functional>
struct ID3D11Device;
struct ID3D11DeviceContext;
void MediaActivate();
void MediaOpenArchive(std::string name,std::vector<uint8_t> bytes);
void MediaDraw(ID3D11Device*,ID3D11DeviceContext*,float height);
void MediaShutdown();
void MediaSuspend();
void MediaOpenFile(std::string name);
void MediaAutoplay();
void MediaCatalogReset();
void MediaCatalogPage(const std::vector<std::string>& paths,const std::vector<uint64_t>& sizes,const std::vector<std::string>& hashes);
void MediaCatalogStatus(std::string status,bool loading);
void Rpf9MediaCatalogStart();
void Rpf9MediaCatalogRefresh();
void Rpf9MediaOpen(std::string path);
void Rpf9MediaRead(std::string path,std::function<void(std::vector<uint8_t>)> done);
void Rpf9MediaLocate(std::string path);
void MediaShowArchives();
void MediaSelectArchive(std::string path);
void MediaGridPreview();
void MediaFullscreenPreview();
void MediaTestExport(std::wstring folder,bool mp4);
void Rpf9MediaSettings();
