#pragma once

#include <afxwin.h>
#include <afxext.h>
#include <boost/integer.hpp>
#include <boost/integer_fwd.hpp>
#include <boost/bimap.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <memory>
#include <optional>
#include <string>
#include <vector>

using namespace std;

#include "BPExportMacros.h"
#include "PKPMExportMacros.h"
#include "P3DDC/P3DDCAPI.h"
#include "P3DGeomObject/P3DGeomObjectPublicAPI.h"
#include "JsonCpp/JsonCppAPI.h"
#include "BPBase/BPBaseAPI.h"
#include "BPDisplay/BPDisplayAPI.h"
#include "BPData/BPDataAPI.h"
#include "BPDataCore/BPDataCoreDef.h"
#include "BPDataCore/BPDataCoreAPI.h"
#include "BPInteraction/BPInteractionAPI.h"
#include "BPFrame/BPFrameAPI.h"
#include "BPSolidCore/BPSolidCoreAPI.h"
#include "BPBase/BPPlatformAPI.h"
#include "TgGe/TgGe.h"
#include "PBBimCore/PBBimCoreAPI.h"
#include "BPApp/PBBimAppAPI.h"
#include "PBPlatform/PBPlatformAPI.h"
#include "BPUIFrameWork/BPUIFrameWorkAPI.h"
#include "PBBimTools/PBBimToolsAPI.h"
#include "BPCoordInput/BPCoordInputAPI.h"

using namespace p3d;
using namespace BIMBase;
using namespace BIMBase::Core;
using namespace BIMBase::Data;
