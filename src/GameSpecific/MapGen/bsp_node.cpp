#include "bsp_node.hpp"

#include <cstdlib>

int BspNode::partition_delim(int l, int h) { return rand() % (h - l) + l; }


BspNode::BspNode(Rect r, BspNode *parent, const part_params &pp)
    : _parent(parent), _rect(r) {
  if (static_cast<int>(_rect.width) > pp.max_width ||
      static_cast<int>(_rect.height) > pp.max_height) {
    split s = static_cast<split>(rand() % 2);
    int size = static_cast<int>(s == split::HORIZONTAL ? _rect.width
                                                       : _rect.height);
    int min_size = s == split::HORIZONTAL ? pp.min_width : pp.min_height;
    int lo = static_cast<int>(size * pp.part_low_bound);
    int hi = static_cast<int>(size * pp.part_high_bound);
    if (hi > lo && lo >= min_size && size - hi + 1 >= min_size)
      partition(pp, s);
  }
}

void BspNode::partition(const part_params &pp, split s) {
  if (s == split::HORIZONTAL) {
    int delim =
        partition_delim(static_cast<int>(_rect.width * pp.part_low_bound),
                        static_cast<int>(_rect.width * pp.part_high_bound));
    _l_child = std::make_unique<BspNode>(
        Rect{_rect.x, _rect.y, static_cast<unsigned int>(delim), _rect.height},
        this, pp);
    _r_child = std::make_unique<BspNode>(
        Rect{_rect.x + delim, _rect.y,
             _rect.width - static_cast<unsigned int>(delim), _rect.height},
        this, pp);
  } else {
    int delim =
        partition_delim(static_cast<int>(_rect.height * pp.part_low_bound),
                        static_cast<int>(_rect.height * pp.part_high_bound));
    _l_child = std::make_unique<BspNode>(
        Rect{_rect.x, _rect.y, _rect.width, static_cast<unsigned int>(delim)},
        this, pp);
    _r_child = std::make_unique<BspNode>(
        Rect{_rect.x, _rect.y + delim, _rect.width,
             _rect.height - static_cast<unsigned int>(delim)},
        this, pp);
  }
}
