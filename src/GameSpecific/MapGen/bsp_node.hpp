#ifndef BSPNODE_H
#define BSPNODE_H

#include "Rect.h"
#include <memory>

struct part_params {
  float part_low_bound;
  float part_high_bound;
  int min_width;
  int min_height;
  int max_width;
  int max_height;
};

class BspNode {
public:
  BspNode(Rect r, BspNode *parent, const part_params &pp);

  const Rect &rect() const { return _rect; }
  const BspNode *left() const { return _l_child.get(); }
  const BspNode *right() const { return _r_child.get(); }
  bool is_leaf() const { return !_l_child && !_r_child; }

private:
  enum split { HORIZONTAL = 0, VERTICAL = 1 };
  int partition_delim(int l, int h);
  void partition(const part_params &pp, split s);

  BspNode *_parent = nullptr;
  std::unique_ptr<BspNode> _l_child;
  std::unique_ptr<BspNode> _r_child;
  Rect _rect;
};

#endif // BSPNODE_H
