
#include "PointGrid.h"
#include <algorithm>
#include <cmath>

PointGrid::PointGrid(int pointsPerSide)
: _pointsPerSide(std::max(pointsPerSide, 0))
, _selected(static_cast<std::size_t>(_pointsPerSide) * static_cast<std::size_t>(_pointsPerSide), 0)
{
}

int PointGrid::pointsPerSide() const
{
    return _pointsPerSide;
}

bool PointGrid::contains(const GridIndex& index) const
{
    return index.column >= 0 && index.column < _pointsPerSide
        && index.row >= 0 && index.row < _pointsPerSide;
}

bool PointGrid::findNearestPoint(const Vec2& position, GridIndex& index) const
{
    // The cell of point k along an axis is [k - 0.5, k + 0.5). Reject positions outside the union
    // of all cells before converting to int, so that far-away or non-finite input is never cast.
    const double lowerBound = -0.5;
    const double upperBound = _pointsPerSide - 0.5;
    if (!(position.x >= lowerBound && position.x < upperBound
          && position.y >= lowerBound && position.y < upperBound)) {
        return false;
    }
    index.column = static_cast<int>(std::floor(position.x + 0.5));
    index.row = static_cast<int>(std::floor(position.y + 0.5));
    return true;
}

bool PointGrid::isSelected(const GridIndex& index) const
{
    return contains(index) && _selected[storageIndex(index)] != 0;
}

void PointGrid::setSelected(const GridIndex& index, bool selected)
{
    if (contains(index)) {
        _selected[storageIndex(index)] = selected ? 1 : 0;
    }
}

void PointGrid::toggle(const GridIndex& index)
{
    setSelected(index, !isSelected(index));
}

void PointGrid::clearSelection()
{
    std::fill(_selected.begin(), _selected.end(), static_cast<unsigned char>(0));
}

std::size_t PointGrid::selectedCount() const
{
    return static_cast<std::size_t>(std::count(_selected.begin(), _selected.end(), 1));
}

std::vector<Vec2> PointGrid::selectedPositions() const
{
    std::vector<Vec2> positions;
    for (int row = 0; row < _pointsPerSide; ++row) {
        for (int column = 0; column < _pointsPerSide; ++column) {
            const GridIndex index{ column, row };
            if (isSelected(index)) {
                positions.push_back(toGridPosition(index));
            }
        }
    }
    return positions;
}

std::size_t PointGrid::storageIndex(const GridIndex& index) const
{
    return static_cast<std::size_t>(index.row) * static_cast<std::size_t>(_pointsPerSide)
        + static_cast<std::size_t>(index.column);
}
