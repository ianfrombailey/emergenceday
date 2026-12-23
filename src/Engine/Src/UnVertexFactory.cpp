// says where the parts of a vertex lie in the vertex buffers, for the shaders of one kind of mesh.
#include "UnVertexFactory.h"
#include "UnRenderingThread.h"

UBOOL GAllowShadowVolumes = 1;

template <class Factory>
class TSetDataCommand final : public FRenderCommand {
public:
    TSetDataCommand(Factory* factory, const typename Factory::FDataType& data) : Resource(factory), Data(data) {}
    DWORD Execute() override
    {
        Resource->Data = Data;
        Resource->UpdateRHI();
        return sizeof(*this);
    }
    const TCHAR* DescribeCommand() const override { return TEXT("TSetResourceDataCommand"); }

private:
    Factory* Resource;
    typename Factory::FDataType Data;
};
template <class Factory>
static void SetData(Factory* factory, const typename Factory::FDataType& data)
{
    if (GIsThreadedRendering)
        EnqueueRenderCommand<TSetDataCommand<Factory>>(factory, data);
    else
        TSetDataCommand<Factory>(factory, data).Execute();
}
void SetVertexFactoryData(FLocalVertexFactory* factory, const FLocalVertexFactory::FDataType& data) { SetData(factory, data); }
void SetVertexFactoryData(FLocalShadowVertexFactory* factory, const FLocalShadowVertexFactory::FDataType& data) { SetData(factory, data); }
