///
/// @file ArrayType.h
/// @brief 数组类型描述类
/// @author zenglj (zenglj@live.com)
/// @version 1.0
/// @date 2026-05-26
///
/// @copyright Copyright (c) 2024
///
#pragma once

#include <cstdint>
#include <numeric>
#include <string>
#include <vector>

#include "Type.h"

class ArrayType final : public Type {

public:
	explicit ArrayType(Type * _elemType, std::vector<int32_t> _dims) : Type(Type::ArrayTyID), elemType(_elemType), dims(std::move(_dims))
	{}

	[[nodiscard]] Type * getElementType() const
	{
		return elemType;
	}

	[[nodiscard]] const std::vector<int32_t> & getDims() const
	{
		return dims;
	}

	[[nodiscard]] bool isPointerLike() const
	{
		return (!dims.empty()) && (dims[0] == 0);
	}

	[[nodiscard]] int64_t getTotalElementCount() const
	{
		if (dims.empty()) {
			return 1;
		}

		int64_t total = 1;
		for (auto d: dims) {
			if (d == 0) {
				continue;
			}
			total *= d;
		}
		return total;
	}

	[[nodiscard]] int32_t getSize() const override
	{
		if (isPointerLike()) {
			return 4;
		}

		return (int32_t) (getTotalElementCount() * elemType->getSize());
	}

	[[nodiscard]] std::string toString() const override
	{
		return elemType->toString();
	}

	[[nodiscard]] std::string getParamSuffix() const
	{
		if (dims.empty()) {
			return "";
		}

		std::string suffix;
		for (auto d: dims) {
			suffix += "[" + std::to_string(d) + "]";
		}
		return suffix;
	}

	[[nodiscard]] std::string getDeclareSuffix() const
	{
		if (isPointerLike()) {
			return getParamSuffix();
		}

		return "[" + std::to_string(getTotalElementCount()) + "]";
	}

private:
	Type * elemType = nullptr;
	std::vector<int32_t> dims;
};
