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
