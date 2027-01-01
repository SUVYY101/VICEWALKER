#pragma once
#include <cstdint>
#include <string>
#include <vector>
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
void MediaCatalogPage(const std::vector<std::string>& paths);
void MediaCatalogStatus(std::string status,bool loading);
void Rpf9MediaCatalogStart();
void Rpf9MediaCatalogRefresh();
void Rpf9MediaOpen(std::string path);
void Rpf9MediaSettings();
