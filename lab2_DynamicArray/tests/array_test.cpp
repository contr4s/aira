#include "array.h"

#include <string>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

namespace {

TEST(ArrayTest, DefaultConstructorCreatesEmptyArray) {
  Array<int> array;
  EXPECT_EQ(array.size(), 0);
}

TEST(ArrayTest, ConstructorWithCapacityStartsEmpty) {
  Array<int> array(4);
  EXPECT_EQ(array.size(), 0);

  for (int i = 0; i < 4; ++i) {
    EXPECT_EQ(array.insert(i + 1), i);
  }

  EXPECT_EQ(array.size(), 4);
  for (int i = 0; i < 4; ++i) {
    EXPECT_EQ(array[i], i + 1);
  }
}

TEST(ArrayTest, GrowsBeyondInitialCapacity) {
  Array<int> array(1);

  for (int i = 0; i < 100; ++i) {
    EXPECT_EQ(array.insert(i), i);
  }

  ASSERT_EQ(array.size(), 100);
  for (int i = 0; i < 100; ++i) {
    EXPECT_EQ(array[i], i);
  }
}

TEST(ArrayTest, ZeroCapacityGrowsOnFirstInsert) {
  Array<int> array(0);

  EXPECT_EQ(array.insert(42), 0);
  EXPECT_EQ(array.size(), 1);
  EXPECT_EQ(array[0], 42);
}

TEST(ArrayTest, InsertAtIndexShiftsElements) {
  Array<int> array;
  array.insert(1);
  array.insert(3);

  EXPECT_EQ(array.insert(1, 2), 1);
  EXPECT_EQ(array.insert(0, 0), 0);
  EXPECT_EQ(array.insert(array.size(), 4), 4);

  const int expected[] = {0, 1, 2, 3, 4};
  ASSERT_EQ(array.size(), 5);
  for (int i = 0; i < 5; ++i) {
    EXPECT_EQ(array[i], expected[i]);
  }
}

TEST(ArrayTest, RemoveShiftsElements) {
  Array<int> array;
  for (int i = 0; i < 5; ++i) {
    array.insert(i);
  }

  array.remove(0);
  EXPECT_EQ(array.size(), 4);
  EXPECT_EQ(array[0], 1);

  array.remove(1);
  EXPECT_EQ(array.size(), 3);
  EXPECT_EQ(array[0], 1);
  EXPECT_EQ(array[1], 3);
  EXPECT_EQ(array[2], 4);

  array.remove(array.size() - 1);
  EXPECT_EQ(array.size(), 2);
  EXPECT_EQ(array[0], 1);
  EXPECT_EQ(array[1], 3);
}

TEST(ArrayTest, RemoveAllElements) {
  Array<int> array;
  for (int i = 0; i < 10; ++i) {
    array.insert(i);
  }

  while (array.size() > 0) {
    array.remove(0);
  }
  EXPECT_EQ(array.size(), 0);

  array.insert(7);
  EXPECT_EQ(array.size(), 1);
  EXPECT_EQ(array[0], 7);
}

TEST(ArrayTest, IndexOperatorReadsAndWrites) {
  Array<int> array;
  array.insert(10);
  array.insert(20);

  array[0] = 11;
  EXPECT_EQ(array[0], 11);
  EXPECT_EQ(array[1], 20);

  const Array<int>& const_array = array;
  EXPECT_EQ(const_array[0], 11);
  EXPECT_EQ(const_array[1], 20);
}

TEST(ArrayTest, CopyConstructorCreatesDeepCopy) {
  Array<int> original;
  for (int i = 0; i < 10; ++i) {
    original.insert(i);
  }

  Array<int> copy(original);
  ASSERT_EQ(copy.size(), original.size());

  copy[0] = 100;
  EXPECT_EQ(original[0], 0);
  EXPECT_EQ(copy[0], 100);

  original.remove(0);
  EXPECT_EQ(copy.size(), 10);
}

TEST(ArrayTest, CopyAssignmentCreatesDeepCopy) {
  Array<int> source;
  for (int i = 0; i < 5; ++i) {
    source.insert(i);
  }

  Array<int> target;
  target.insert(99);
  target = source;

  ASSERT_EQ(target.size(), 5);
  target[0] = 42;
  EXPECT_EQ(source[0], 0);
}

TEST(ArrayTest, SelfAssignmentKeepsArrayValid) {
  Array<int> array;
  array.insert(1);
  array.insert(2);

  array = array;

  ASSERT_EQ(array.size(), 2);
  EXPECT_EQ(array[0], 1);
  EXPECT_EQ(array[1], 2);
}

TEST(ArrayTest, MoveConstructorTransfersOwnership) {
  Array<int> source;
  for (int i = 0; i < 5; ++i) {
    source.insert(i);
  }

  Array<int> moved(std::move(source));

  ASSERT_EQ(moved.size(), 5);
  for (int i = 0; i < 5; ++i) {
    EXPECT_EQ(moved[i], i);
  }
  EXPECT_EQ(source.size(), 0);

  source.insert(7);
  EXPECT_EQ(source.size(), 1);
  EXPECT_EQ(source[0], 7);
}

TEST(ArrayTest, MoveAssignmentTransfersOwnership) {
  Array<int> source;
  for (int i = 0; i < 5; ++i) {
    source.insert(i);
  }

  Array<int> target;
  target.insert(99);
  target = std::move(source);

  ASSERT_EQ(target.size(), 5);
  for (int i = 0; i < 5; ++i) {
    EXPECT_EQ(target[i], i);
  }
  EXPECT_EQ(source.size(), 0);
}

TEST(ArrayTest, StringInsertRemoveAndIteration) {
  Array<std::string> array;
  array.insert("alpha");
  array.insert("gamma");

  EXPECT_EQ(array.insert(1, "beta"), 1);
  ASSERT_EQ(array.size(), 3);
  EXPECT_EQ(array[0], "alpha");
  EXPECT_EQ(array[1], "beta");
  EXPECT_EQ(array[2], "gamma");

  std::vector<std::string> forward;
  for (auto it = array.iterator(); it.hasNext(); it.next()) {
    forward.push_back(it.get());
  }
  EXPECT_EQ(forward, std::vector<std::string>({"alpha", "beta", "gamma"}));

  array.remove(1);
  EXPECT_EQ(array[1], "gamma");

  std::vector<std::string> backward;
  for (auto it = array.reverseIterator(); it.hasNext(); it.next()) {
    backward.push_back(it.get());
  }
  EXPECT_EQ(backward, std::vector<std::string>({"gamma", "alpha"}));
}

TEST(ArrayTest, InsertInMiddleDuringGrowth) {
  Array<std::string> array(2);
  array.insert("a");
  array.insert("c");

  EXPECT_EQ(array.insert(1, "b"), 1);
  ASSERT_EQ(array.size(), 3);
  EXPECT_EQ(array[0], "a");
  EXPECT_EQ(array[1], "b");
  EXPECT_EQ(array[2], "c");
}

TEST(ArrayTest, StringCopyAndMove) {
  Array<std::string> original;
  original.insert(std::string(100, 'x'));
  original.insert("second");

  Array<std::string> copy(original);
  copy[0] = "changed";
  EXPECT_EQ(original[0], std::string(100, 'x'));

  Array<std::string> moved(std::move(copy));
  EXPECT_EQ(copy.size(), 0);
  ASSERT_EQ(moved.size(), 2);
  EXPECT_EQ(moved[0], "changed");
  EXPECT_EQ(moved[1], "second");
}

TEST(ArrayTest, ForwardIteratorVisitsAllElements) {
  Array<int> array;
  for (int i = 1; i <= 10; ++i) {
    array.insert(i);
  }

  std::vector<int> values;
  for (auto it = array.iterator(); it.hasNext(); it.next()) {
    values.push_back(it.get());
  }

  EXPECT_EQ(values, std::vector<int>({1, 2, 3, 4, 5, 6, 7, 8, 9, 10}));
}

TEST(ArrayTest, ReverseIteratorVisitsAllElementsBackwards) {
  Array<int> array;
  for (int i = 1; i <= 5; ++i) {
    array.insert(i);
  }

  std::vector<int> values;
  for (auto it = array.reverseIterator(); it.hasNext(); it.next()) {
    values.push_back(it.get());
  }

  EXPECT_EQ(values, std::vector<int>({5, 4, 3, 2, 1}));
}

TEST(ArrayTest, EmptyArrayIteratorsHaveNoElements) {
  Array<int> array;

  EXPECT_FALSE(array.iterator().hasNext());
  EXPECT_FALSE(array.reverseIterator().hasNext());

  const Array<int>& const_array = array;
  EXPECT_FALSE(const_array.iterator().hasNext());
  EXPECT_FALSE(const_array.reverseIterator().hasNext());
}

TEST(ArrayTest, SingleElementIteratorIsVisited) {
  Array<int> array;
  array.insert(42);

  std::vector<int> values;
  for (auto it = array.iterator(); it.hasNext(); it.next()) {
    values.push_back(it.get());
  }

  EXPECT_EQ(values, std::vector<int>({42}));
}

TEST(ArrayTest, IteratorSetChangesElement) {
  Array<int> array;
  array.insert(1);
  array.insert(2);

  auto it = array.iterator();
  it.set(10);
  EXPECT_EQ(array[0], 10);

  it.next();
  it.set(20);
  EXPECT_EQ(array[1], 20);
}

TEST(ArrayTest, ConstIteratorReadsElements) {
  Array<int> array;
  for (int i = 0; i < 5; ++i) {
    array.insert(i);
  }
  const Array<int>& const_array = array;

  std::vector<int> values;
  for (auto it = const_array.iterator(); it.hasNext(); it.next()) {
    values.push_back(it.get());
  }
  EXPECT_EQ(values, std::vector<int>({0, 1, 2, 3, 4}));

  std::vector<int> reversed;
  for (auto it = const_array.reverseIterator(); it.hasNext(); it.next()) {
    reversed.push_back(it.get());
  }
  EXPECT_EQ(reversed, std::vector<int>({4, 3, 2, 1, 0}));
}

TEST(ArrayTest, IteratorStopsAfterLastElement) {
  Array<int> array;
  array.insert(1);

  auto it = array.iterator();
  EXPECT_TRUE(it.hasNext());
  it.next();
  EXPECT_FALSE(it.hasNext());
}

}
