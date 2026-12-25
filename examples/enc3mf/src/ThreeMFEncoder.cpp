#include "ThreeMFEncoder.h"

#include "prt/AttributeMap.h"
#include "prtx/EncodeOptions.h"
#include "prtx/EncoderInfoBuilder.h"
#include "prtx/Exception.h"
#include "prtx/GenerateContext.h"
#include "prtx/ShapeIterator.h"

#include <vector>

namespace {

constexpr auto BASE_NAME = L"baseName";
constexpr auto ERROR_FALLBACK = L"errorFallback";

const prtx::EncodePreparator::PreparationFlags PREPARATION_FLAGS =
    prtx::EncodePreparator::PreparationFlags()
        .instancing(false)
        .triangulate(true)
        .mergeVertices(true);

} // namespace

const std::wstring ThreeMFEncoder::ID = L"com.esri.prt.examples.ThreeMFEncoder";

void ThreeMFEncoder::init(prtx::GenerateContext&) {
    auto meshNames = mNamePreparator.newNamespace();
    auto materialNames = mNamePreparator.newNamespace();
    mEncodePreparator = prtx::EncodePreparator::create(true, mNamePreparator, meshNames, materialNames);
}

void ThreeMFEncoder::encode(prtx::GenerateContext& context, size_t initialShapeIndex) {
    const auto* initialShape = context.getInitialShape(initialShapeIndex);
    const auto leaves = prtx::LeafIterator::create(context, initialShapeIndex);
    for (auto shape = leaves->getNext(); shape; shape = leaves->getNext())
        mEncodePreparator->add(context.getCache(), shape, initialShape->getAttributeMap());
}

void ThreeMFEncoder::finish(prtx::GenerateContext&) {
    std::vector<prtx::EncodePreparator::FinalizedInstance> instances;
    mEncodePreparator->fetchFinalizedInstances(instances, PREPARATION_FLAGS);

    throw prtx::StatusException(prt::STATUS_ENCODE_FAILED, "3MF writing is not implemented; no file was written.");
}

ThreeMFEncoderFactory* ThreeMFEncoderFactory::createInstance() {
    prtx::EncoderInfoBuilder info;
    info.setID(ThreeMFEncoder::ID);
    info.setName(L"3MF Encoder (Development Scaffold)");
    info.setDescription(L"Prepares CGA geometry for future 3MF export; does not write files.");
    info.setType(prt::CT_GEOMETRY);
    info.setExtension(L".3mf");

    prtx::PRTUtils::AttributeMapBuilderPtr options(prt::AttributeMapBuilder::create());
    options->setString(BASE_NAME, L"model");
    options->setBool(ERROR_FALLBACK, prtx::PRTX_FALSE);
    info.setDefaultOptions(options->createAttributeMap());

    prtx::EncodeOptionsAnnotator annotations(info);
    annotations.option(BASE_NAME)
        .setLabel(L"Base Name")
        .setOrder(0.0)
        .setGroup(L"General Settings", 0.0)
        .setDescription(L"Base name for future 3MF output.");
    annotations.option(ERROR_FALLBACK).flagAsHidden();

    return new ThreeMFEncoderFactory(info.create());
}
