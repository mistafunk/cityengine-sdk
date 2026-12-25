#pragma once

#include "prtx/EncodePreparator.h"
#include "prtx/Encoder.h"
#include "prtx/EncoderFactory.h"
#include "prtx/Singleton.h"

#include <string>

class ThreeMFEncoder : public prtx::GeometryEncoder {
public:
    static const std::wstring ID;

    using prtx::GeometryEncoder::GeometryEncoder;

    void init(prtx::GenerateContext& context) override;
    void encode(prtx::GenerateContext& context, size_t initialShapeIndex) override;
    void finish(prtx::GenerateContext& context) override;

private:
    prtx::DefaultNamePreparator mNamePreparator;
    prtx::EncodePreparatorPtr mEncodePreparator;
};

class ThreeMFEncoderFactory : public prtx::EncoderFactory, public prtx::Singleton<ThreeMFEncoderFactory> {
public:
    static ThreeMFEncoderFactory* createInstance();

    explicit ThreeMFEncoderFactory(const prt::EncoderInfo* info) : prtx::EncoderFactory(info) {}

    ThreeMFEncoder* create(const prt::AttributeMap* defaultOptions, prt::Callbacks* callbacks) const override {
        return new ThreeMFEncoder(getID(), defaultOptions, callbacks);
    }
};
