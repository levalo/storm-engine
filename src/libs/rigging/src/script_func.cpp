#include "script_func.h"
#include "entity.h"
#include "core.h"
#include "s_import_func.h"
#include "sail.h"
#include "v_s_stack.h"
#include "dx9render.h"
#include "model.h"
#include "shared/messages.h"
#include "string_compare.hpp"

#include <array>
#include <optional>
#include <string>
#include <unordered_map>

extern float g_fSailHoleDepend;
// extern float GetSailSpeed(int holeQ,int holeMax,float maxSpeed,float fSailHoleDepend);

uint32_t _ShipSailState(VS_STACK *pS)
{
    auto *pChrIdx = (VDATA *)pS->Pop();
    if (!pChrIdx)
        return IFUNCRESULT_FAILED;
    const auto nChrIdx = pChrIdx->GetInt();

    auto *pVR = (VDATA *)pS->Push();
    if (!pVR)
        return IFUNCRESULT_FAILED;

    // find sail class
    if (const auto eid = core.GetEntityId("SAIL"))
    {
        const int32_t n = static_cast<SAIL *>(core.GetEntityPointer(eid))->GetSailStateForCharacter(nChrIdx);
        pVR->Set(n);
    }
    else
        pVR->Set(0);

    return IFUNCRESULT_OK;
}

uint32_t _GetAssembledString(VS_STACK *pS)
{
    auto *pAttrPnt = (VDATA *)pS->Pop();
    if (!pAttrPnt)
        return IFUNCRESULT_FAILED;
    auto *pAttr = pAttrPnt->GetAClass();

    auto *pFormatStr = (VDATA *)pS->Pop();
    if (!pFormatStr)
        return IFUNCRESULT_FAILED;
    auto *const formatStr = pFormatStr->GetString();

    std::string retString;
    retString.reserve(1024);
    if (formatStr != nullptr && pAttr != nullptr)
    {
        bool bBuildAccessString = false;
        std::string accessString;
        accessString.reserve(1024);
        for (int i = 0;; i++)
        {
            if (formatStr[i] == '#' || !formatStr[i])
            {
                if (bBuildAccessString)
                {
                    if (accessString.size() > 1)
                    {
                        int nAttrNameStart = 1;
                        if (accessString[0] == 'f' && accessString[1] == '.')
                        {
                            nAttrNameStart = 3;
                        }
                        ATTRIBUTES *pA = pAttr->FindAClass(pAttr, accessString.c_str() + nAttrNameStart);
                        if (pA != nullptr && pA->HasValue())
                        {
                            const char *writeStr = pA->GetThisAttr();
                            switch (accessString[0])
                            {
                            case 's':
                                retString += writeStr;
                                break;
                            case 'f': {
                                char tmpp[256];
                                float ftmp = 0.f;
                                sscanf(writeStr, "%f", &ftmp);
                                if (nAttrNameStart == 1)
                                    sprintf_s(tmpp, "%f", ftmp);
                                else
                                {
                                    char tmpFmtStr[5];
                                    tmpFmtStr[0] = '%';
                                    tmpFmtStr[1] = '.';
                                    tmpFmtStr[2] = accessString[2];
                                    tmpFmtStr[3] = 'f';
                                    tmpFmtStr[4] = 0;
                                    sprintf_s(tmpp, tmpFmtStr, ftmp);
                                }
                                retString += tmpp;
                            }
                            break;
                            case 'd': {
                                char tmpp[256];
                                int ntmp = 0;
                                sscanf(writeStr, "%d", &ntmp);
                                sprintf_s(tmpp, "%d", ntmp);
                                retString += tmpp;
                            }
                            break;
                            }
                        }
                    }
                }
                else
                    retString += accessString;
                bBuildAccessString = !bBuildAccessString;
                accessString.clear();
            }
            else
            {
                accessString += formatStr[i];
            }
            if (!formatStr[i])
                break;
        }
    }

    auto *pVR = (VDATA *)pS->Push();
    if (!pVR)
        return IFUNCRESULT_FAILED;
    pVR->Set(retString);
    return IFUNCRESULT_OK;
}

uint32_t _funcGetSailSpeed(VS_STACK *pS)
{
    auto *pSailPow = (VDATA *)pS->Pop();
    const float fSailPow = pSailPow->GetFloat();

    auto *pHoleMax = (VDATA *)pS->Pop();
    const int32_t nHoleMax = pHoleMax->GetInt();

    auto *pHoleQ = (VDATA *)pS->Pop();
    const int32_t nHoleQ = pHoleQ->GetInt();

    auto *pVR = (VDATA *)pS->Push();
    if (!pVR)
        return IFUNCRESULT_FAILED;
    pVR->Set(fSailPow - GetSailSpeed(nHoleQ, nHoleMax, fSailPow));

    return IFUNCRESULT_OK;
}

uint32_t _RandomHole2Sail(VS_STACK *pS)
{
    VDATA *pData;

    if (!(pData = (VDATA *)pS->Pop()))
        return IFUNCRESULT_FAILED;
    int _addHoleQ = pData->GetInt();
    if (!(pData = (VDATA *)pS->Pop()))
        return IFUNCRESULT_FAILED;
    const uint32_t _holeData = pData->GetInt();
    if (!(pData = (VDATA *)pS->Pop()))
        return IFUNCRESULT_FAILED;
    int _maxHole = pData->GetInt();
    if (!(pData = (VDATA *)pS->Pop()))
        return IFUNCRESULT_FAILED;
    const int _groupNum = pData->GetInt();
    if (!(pData = (VDATA *)pS->Pop()))
        return IFUNCRESULT_FAILED;
    const char *_reyName = pData->GetString();
    if (!(pData = (VDATA *)pS->Pop()))
        return IFUNCRESULT_FAILED;
    const int _chrIdx = pData->GetInt();

    auto *pVR = (VDATA *)pS->Push();
    if (!pVR)
        return IFUNCRESULT_FAILED;

    SAILONE_BASE *pSail = nullptr;
    if (const auto ei = core.GetEntityId("sail"))
    {
        pSail = static_cast<SAIL_BASE *>(core.GetEntityPointer(ei))
                    ->FindSailForCharacter(_chrIdx, _reyName, _groupNum);
    }

    int holeArraySize = 0;
    int holeIdx[20];
    uint32_t holeMask = _holeData;
    for (int i = 0; holeMask > 0; i++, holeMask >>= 1)
        if (!(holeMask & 1))
            holeIdx[holeArraySize++] = i;

    holeMask = _holeData;
    while (holeArraySize > 0 && _addHoleQ > 0)
    {
        const int i = rand() % holeArraySize;
        holeMask |= 1 << holeIdx[i];
        holeArraySize--;
        _addHoleQ--;
        holeIdx[i] = holeIdx[holeArraySize];
    }

    if (pSail != nullptr && holeMask != _holeData)
    {
        pSail->SetAllHole(holeMask);
        pSail->CalculateMirrorSailIndex();
    }

    pVR->Set(static_cast<int32_t>(holeMask));

    return IFUNCRESULT_OK;
}

uint32_t _DeleteOneSailHole(VS_STACK *pS)
{
    VDATA *pData;

    if (!(pData = (VDATA *)pS->Pop()))
        return IFUNCRESULT_FAILED;
    int _delHoleQ = pData->GetInt();
    if (!(pData = (VDATA *)pS->Pop()))
        return IFUNCRESULT_FAILED;
    const uint32_t _holeData = pData->GetInt();
    if (!(pData = (VDATA *)pS->Pop()))
        return IFUNCRESULT_FAILED;
    const char *_reyName = pData->GetString();
    if (!(pData = (VDATA *)pS->Pop()))
        return IFUNCRESULT_FAILED;
    const char *_groupName = pData->GetString();
    if (!(pData = (VDATA *)pS->Pop()))
        return IFUNCRESULT_FAILED;
    const int _chrIdx = pData->GetInt();

    auto *pVR = (VDATA *)pS->Push();
    if (!pVR)
        return IFUNCRESULT_FAILED;

    int _groupNum;
    sscanf(_groupName, "%d", &_groupNum);

    SAILONE_BASE *pSail = nullptr;
    if (const auto ei = core.GetEntityId("sail"))
    {
        pSail = static_cast<SAIL_BASE *>(core.GetEntityPointer(ei))
                    ->FindSailForCharacter(_chrIdx, _reyName, _groupNum);
    }

    int holeArraySize = 0;
    int holeIdx[20];
    uint32_t holeMask = _holeData;
    for (int i = 0; holeMask > 0; i++, holeMask >>= 1)
        if (holeMask & 1)
            holeIdx[holeArraySize++] = i;

    holeMask = _holeData;
    while (holeArraySize > 0 && _delHoleQ > 0)
    {
        const int i = rand() % holeArraySize;
        holeMask &= ~(1 << holeIdx[i]);
        holeArraySize--;
        _delHoleQ--;
        holeIdx[i] = holeIdx[holeArraySize];
    }

    if (pSail != nullptr && holeMask != _holeData)
    {
        pSail->SetAllHole(holeMask);
        pSail->CalculateMirrorSailIndex();
    }

    pVR->Set(static_cast<int32_t>(holeMask));

    return IFUNCRESULT_OK;
}

uint32_t _GetSailSpeed(VS_STACK *pS)
{
    const float fSailHoleDepend = static_cast<VDATA *>(pS->Pop())->GetFloat();
    const float fMaxSpeed = static_cast<VDATA *>(pS->Pop())->GetFloat();
    const int32_t nHoleMax = static_cast<VDATA *>(pS->Pop())->GetInt();
    const int32_t nHoleQ = static_cast<VDATA *>(pS->Pop())->GetInt();
    auto *pVR = static_cast<VDATA *>(pS->Push());
    if (!pVR)
        return IFUNCRESULT_FAILED;
    pVR->Set(GetSailSpeed(nHoleQ, nHoleMax, fMaxSpeed, fSailHoleDepend));
    return IFUNCRESULT_OK;
}

namespace
{
// Union of all hierarchy node boxes, same as SHIP::CalcRealBoxsize, for a model that is not in the scene.
std::optional<std::array<float, 3>> CalcModelBox(const std::string &model)
{
    const auto modelId = core.CreateEntity("MODELR");
    if (!modelId)
        return std::nullopt;

    auto *rs = static_cast<VDX9RENDER *>(core.GetService("dx9render"));
    if (rs)
        rs->SetLoadTextureEnable(false);
    const bool loaded = core.Send_Message(modelId, "ls", MSG_MODEL_LOAD_GEO, model.c_str()) != 0;
    if (rs)
        rs->SetLoadTextureEnable(true);

    // a failed load erases the entity itself
    auto *pModel = loaded ? static_cast<MODEL *>(core.GetEntityPointer(modelId)) : nullptr;
    if (!pModel)
        return std::nullopt;

    float x1 = 1e+8f, x2 = -1e+8f, y1 = 1e+8f, y2 = -1e+8f, z1 = 1e+8f, z2 = -1e+8f;
    GEOS::INFO ginfo;
    for (int32_t i = 0;; i++)
    {
        NODE *pN = pModel->GetNode(i);
        if (!pN)
            break;
        pN->geo->GetInfo(ginfo);
        const CVECTOR vBC = pN->glob_mtx.Pos() + CVECTOR(ginfo.boxcenter.x, ginfo.boxcenter.y, ginfo.boxcenter.z);
        const CVECTOR vBS = CVECTOR(ginfo.boxsize.x, ginfo.boxsize.y, ginfo.boxsize.z) / 2.0f;
        x1 = std::min(x1, vBC.x - vBS.x);
        x2 = std::max(x2, vBC.x + vBS.x);
        y1 = std::min(y1, vBC.y - vBS.y);
        y2 = std::max(y2, vBC.y + vBS.y);
        z1 = std::min(z1, vBC.z - vBS.z);
        z2 = std::max(z2, vBC.z + vBS.z);
    }
    core.EraseEntity(modelId);
    if (x1 > x2)
        return std::nullopt;
    return std::array<float, 3>{x2 - x1, y2 - y1, z2 - z1};
}
} // namespace

uint32_t _GetShipModelBox(VS_STACK *pS)
{
    static std::unordered_map<std::string, std::optional<std::array<float, 3>>> cache;

    const int32_t iAxis = static_cast<VDATA *>(pS->Pop())->GetInt();
    // copy before Push(): the popped slot is reused for the result
    const char *model = static_cast<VDATA *>(pS->Pop())->GetString();
    std::string key = model ? model : "";
    auto *pVR = static_cast<VDATA *>(pS->Push());
    if (!pVR)
        return IFUNCRESULT_FAILED;

    for (auto &c : key)
        c = c == '/' ? '\\' : static_cast<char>(std::tolower(static_cast<unsigned char>(c)));

    auto it = cache.find(key);
    if (it == cache.end())
    {
        it = cache.emplace(key, key.empty() ? std::nullopt : CalcModelBox(key)).first;
        if (!it->second)
            core.Trace("GetShipModelBox: unable to load model '%s'", key.c_str());
    }

    float result = 0.0f;
    if (it->second && iAxis >= 0 && iAxis < 3)
        result = (*it->second)[iAxis];
    pVR->Set(result);
    return IFUNCRESULT_OK;
}

bool SCRIPT_RIGGING_FILES::Init()
{
    IFUNCINFO sIFuncInfo;

    sIFuncInfo.nArguments = 4;
    sIFuncInfo.pFuncName = "GetSailSpeed";
    sIFuncInfo.pReturnValueName = "float";
    sIFuncInfo.pFuncAddress = _GetSailSpeed;
    core.SetScriptFunction(&sIFuncInfo);

    sIFuncInfo.nArguments = 2;
    sIFuncInfo.pFuncName = "GetShipModelBox";
    sIFuncInfo.pReturnValueName = "float";
    sIFuncInfo.pFuncAddress = _GetShipModelBox;
    core.SetScriptFunction(&sIFuncInfo);

    sIFuncInfo.nArguments = 3;
    sIFuncInfo.pFuncName = "funcGetSailSpeed";
    sIFuncInfo.pReturnValueName = "float";
    sIFuncInfo.pFuncAddress = _funcGetSailSpeed;
    core.SetScriptFunction(&sIFuncInfo);

    sIFuncInfo.nArguments = 6;
    sIFuncInfo.pFuncName = "RandomHole2Sail";
    sIFuncInfo.pReturnValueName = "int";
    sIFuncInfo.pFuncAddress = _RandomHole2Sail;
    core.SetScriptFunction(&sIFuncInfo);

    sIFuncInfo.nArguments = 5;
    sIFuncInfo.pFuncName = "DeleteOneSailHole";
    sIFuncInfo.pReturnValueName = "int";
    sIFuncInfo.pFuncAddress = _DeleteOneSailHole;
    core.SetScriptFunction(&sIFuncInfo);

    sIFuncInfo.nArguments = 2;
    sIFuncInfo.pFuncName = "GetAssembledString";
    sIFuncInfo.pReturnValueName = "string";
    sIFuncInfo.pFuncAddress = _GetAssembledString;
    core.SetScriptFunction(&sIFuncInfo);

    sIFuncInfo.nArguments = 1;
    sIFuncInfo.pFuncName = "ShipSailState";
    sIFuncInfo.pReturnValueName = "float";
    sIFuncInfo.pFuncAddress = _ShipSailState;
    core.SetScriptFunction(&sIFuncInfo);

    return true;
}
