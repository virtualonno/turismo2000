#include "camera.h"
#include "type_info.h"

CameraBase::~CameraBase()
{
}

void CameraBase::applyProjection()
{
}

void CameraBase::applyView()
{
}

void CameraBase::update(Control *)
{
}

extern "C" int *getCameraBaseTypeInfo()
{
    if (!__ti10CameraBase[0])
        __rtti_user(__ti10CameraBase, "10CameraBase");
    return __ti10CameraBase;
}
