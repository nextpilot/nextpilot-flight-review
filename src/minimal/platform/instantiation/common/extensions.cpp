#include "extensions.h"

namespace nextpilot::plotscope::instantiation {

namespace {
QVector<SingletonServiceDescriptor> &registry()
{
    static QVector<SingletonServiceDescriptor> table;
    return table;
}
} // namespace

void appendSingletonDescriptor(const SingletonServiceDescriptor &descriptor) { registry().append(descriptor); }

const QVector<SingletonServiceDescriptor> &getSingletonServiceDescriptors() { return registry(); }

} // namespace nextpilot::plotscope::instantiation
