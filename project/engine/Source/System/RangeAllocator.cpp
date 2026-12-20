#include "RangeAllocator.h"
#include <algorithm>

Range RangeAllocator::Allocate(uint32_t count) {
	if (count == 0) {
		return {};
	}

	for (size_t i = 0; i < freeRanges_.size(); ++i) {
		Range &freeRange = freeRanges_[i];
		if (freeRange.count < count) {
			continue;
		}

		Range result = { .offset = freeRange.offset, .count = count };
		freeRange.offset += count;
		freeRange.count -= count;
		if (freeRange.count == 0) {
			freeRanges_.erase(freeRanges_.begin() + i);
		}
		return result;
	}
	return {};
}

void RangeAllocator::Free(Range range) {
	if (!range.IsValid() || range.offset > capacity_ || range.count > capacity_ - range.offset) {
		return;
	}

	freeRanges_.emplace_back(range);
	std::sort(freeRanges_.begin(), freeRanges_.end(), [](const Range &a, const Range &b) {
		return a.offset < b.offset;
		});

	std::vector<Range> mergedRanges;
	mergedRanges.reserve(freeRanges_.size());
	for (const Range &current : freeRanges_) {
		if (mergedRanges.empty()) {
			mergedRanges.emplace_back(current);
			continue;
		}

		Range &previous = mergedRanges.back();
		const uint32_t previousEnd = previous.offset + previous.count;
		if (current.offset == previousEnd) {
			previous.count += current.count;
		} else {
			mergedRanges.emplace_back(current);
		}
	}
	freeRanges_ = std::move(mergedRanges);
}

void RangeAllocator::Clear() {
	freeRanges_.clear();
	if (capacity_ > 0) {
		freeRanges_.emplace_back(Range{ .offset = 0, .count = capacity_ });
	}
}

uint32_t RangeAllocator::GetCapacity() const {
	return capacity_;
}
