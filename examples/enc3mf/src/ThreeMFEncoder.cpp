#include "ThreeMFEncoder.h"

#include "lib3mf_implicit.hpp"
#include "prt/AttributeMap.h"
#include "prt/Callbacks.h"
#include "prtx/EncodeOptions.h"
#include "prtx/EncoderInfoBuilder.h"
#include "prtx/Exception.h"
#include "prtx/GenerateContext.h"
#include "prtx/Geometry.h"
#include "prtx/Mesh.h"
#include "prtx/ShapeIterator.h"
#include "prtx/ShapeUtils.h"

#include <cmath>
#include <limits>
#include <vector>

namespace {

constexpr auto BASE_NAME = L"baseName";
constexpr auto ERROR_FALLBACK = L"errorFallback";
constexpr auto EXTENSION = L".3mf";
constexpr double MILLIMETERS_PER_METER = 1000.0;

const prtx::EncodePreparator::PreparationFlags PREPARATION_FLAGS =
    prtx::EncodePreparator::PreparationFlags()
        .instancingMode(prtx::Instancing::NONE)
        .triangulate(true)
        .mergeVertices(true);

float toMillimeters(double value) {
    const double millimeters = value * MILLIMETERS_PER_METER;
    if (!std::isfinite(millimeters) || std::abs(millimeters) > std::numeric_limits<float>::max())
        throw prtx::StatusException(prt::STATUS_ENCODE_FAILED, "A vertex coordinate is outside the 3MF range.");
    return static_cast<float>(millimeters);
}

void addMesh(Lib3MF::CModel& model, const prtx::Mesh& mesh, const prtx::DoubleVector& transform,
             const Lib3MF::sTransform& identity) {
    const auto& coords = mesh.getVertexCoords();
    std::vector<Lib3MF::sPosition> vertices;
    vertices.reserve(coords.size() / 3);
    for (size_t i = 0; i < coords.size(); i += 3) {
        double world[3];
        prtx::ShapeUtils::transformPoint(transform, &coords[i], world);
        // Rotate CityEngine's right-handed Y-up coordinates to 3MF's Z-up coordinates.
        vertices.push_back({{toMillimeters(world[0]), toMillimeters(-world[2]), toMillimeters(world[1])}});
    }

    // Baking a mirrored transform requires reversing the triangle winding.
    const double determinant = transform[0] * (transform[5] * transform[10] - transform[9] * transform[6])
                             - transform[4] * (transform[1] * transform[10] - transform[9] * transform[2])
                             + transform[8] * (transform[1] * transform[6] - transform[5] * transform[2]);
    const bool mirrored = determinant < 0;
    const auto faceCount = mesh.getFaceCount();
    std::vector<Lib3MF::sTriangle> triangles;
    triangles.reserve(faceCount);
    for (uint32_t i = 0; i < faceCount; ++i) {
        if (mesh.getFaceVertexCount(i) != 3)
            throw prtx::StatusException(prt::STATUS_ENCODE_FAILED, "PRT returned a non-triangular face.");
        const auto* indices = mesh.getFaceVertexIndices(i);
        triangles.push_back({{indices[0], indices[mirrored ? 2 : 1], indices[mirrored ? 1 : 2]}});
    }

    const auto object = model.AddMeshObject();
    object->SetGeometry(vertices, triangles);
    model.AddBuildItem(object.get(), identity);
}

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
    auto* output = dynamic_cast<prt::SimpleOutputCallbacks*>(getCallbacks());
    if (!output)
        throw prtx::StatusException(prt::STATUS_ILLEGAL_CALLBACK_OBJECT, "3MF export requires binary output callbacks.");

    std::vector<prtx::EncodePreparator::FinalizedInstance> instances;
    mEncodePreparator->fetchFinalizedInstances(instances, PREPARATION_FLAGS);

    std::vector<Lib3MF_uint8> bytes;
    try {
        const auto lib = Lib3MF::CWrapper::loadLibrary();
        const auto model = lib->CreateModel();
        model->SetUnit(Lib3MF::eModelUnit::MilliMeter);
        const auto identity = lib->GetIdentityTransform();

        bool hasGeometry = false;
        for (const auto& instance : instances) {
            for (const auto& mesh : instance.getGeometry()->getMeshes()) {
                if (mesh->getFaceCount() == 0)
                    continue;
                addMesh(*model, *mesh, instance.getTransformation(), identity);
                hasGeometry = true;
            }
        }
        if (!hasGeometry)
            throw prtx::StatusException(prt::STATUS_ENCODE_FAILED, "No mesh geometry to export to 3MF.");

        model->QueryWriter("3mf")->WriteToBuffer(bytes);
    } catch (const Lib3MF::ELib3MFException& e) {
        throw prtx::StatusException(prt::STATUS_ENCODE_FAILED, e.what());
    }

    const std::wstring fileName = getOptions()->getString(BASE_NAME) + std::wstring(EXTENSION);
    prt::Status openStatus = prt::STATUS_OK;
    const auto handle = output->open(ID.c_str(), prt::CT_GEOMETRY, fileName.c_str(),
                                     prt::SimpleOutputCallbacks::SE_NATIVE,
                                     prt::SimpleOutputCallbacks::OPENMODE_ALWAYS, &openStatus);
    if (openStatus != prt::STATUS_OK)
        throw prtx::StatusException(openStatus, "Could not open the 3MF output.");

    const auto writeStatus = output->write(handle, bytes.data(), bytes.size());
    const auto closeStatus = output->close(handle, nullptr, 0);
    if (writeStatus != prt::STATUS_OK)
        throw prtx::StatusException(writeStatus, "Could not write the 3MF output.");
    if (closeStatus != prt::STATUS_OK)
        throw prtx::StatusException(closeStatus, "Could not close the 3MF output.");
}

ThreeMFEncoderFactory* ThreeMFEncoderFactory::createInstance() {
    prtx::EncoderInfoBuilder info;
    info.setID(ThreeMFEncoder::ID);
    info.setName(L"3MF Encoder");
    info.setDescription(L"Exports CGA mesh geometry to 3MF.");
    info.setType(prt::CT_GEOMETRY);
    info.setExtension(EXTENSION);

    prtx::PRTUtils::AttributeMapBuilderPtr options(prt::AttributeMapBuilder::create());
    options->setString(BASE_NAME, L"model");
    options->setBool(ERROR_FALLBACK, prtx::PRTX_FALSE);
    info.setDefaultOptions(options->createAttributeMap());

    prtx::EncodeOptionsAnnotator annotations(info);
    annotations.option(BASE_NAME)
        .setLabel(L"Base Name")
        .setOrder(0.0)
        .setGroup(L"General Settings", 0.0)
        .setDescription(L"Base name of the written 3MF file.");
    annotations.option(ERROR_FALLBACK).flagAsHidden();

    return new ThreeMFEncoderFactory(info.create());
}
