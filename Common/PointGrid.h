#ifndef PointGrid_h
#define PointGrid_h

#include "Geometry.h"
#include <cstddef>
#include <vector>

//! Integer address of a grid point.
struct GridIndex
{
    int column = 0;
    int row = 0;
};

inline bool operator==(const GridIndex& a, const GridIndex& b)
{
    return a.column == b.column && a.row == b.row;
}

//! Orders grid indices row by row, then column by column.
inline bool operator<(const GridIndex& a, const GridIndex& b)
{
    return a.row != b.row ? a.row < b.row : a.column < b.column;
}

//! Grid-space position of a grid point (grid point (c, r) sits exactly at (c, r)).
inline Vec2 toGridPosition(const GridIndex& index)
{
    return Vec2(index.column, index.row);
}

//! PointGrid is the model of a square grid of points, each of which is either selected
//! (highlighted) or not. It knows nothing about rendering or window coordinates.
class PointGrid
{
public:
    //! Create a grid of pointsPerSide x pointsPerSide unselected points.
    explicit PointGrid(int pointsPerSide);

    //! Number of points along each side.
    int pointsPerSide() const;
    //! True if the index addresses a point of this grid.
    bool contains(const GridIndex& index) const;
    //! Find the grid point whose cell (the unit square centered on the point) contains the
    //! given grid-space position, i.e. the nearest grid point, if the position is on the grid.
    //! \param position     Grid-space position.
    //! \param index        Receives the nearest grid point on success.
    //! \return             False if the position lies outside every cell of the grid.
    bool findNearestPoint(const Vec2& position, GridIndex& index) const;

    //! Selection state of a point. Indices outside the grid are never selected.
    bool isSelected(const GridIndex& index) const;
    //! Set the selection state of a point. Indices outside the grid are ignored.
    void setSelected(const GridIndex& index, bool selected);
    //! Invert the selection state of a point. Indices outside the grid are ignored.
    void toggle(const GridIndex& index);
    //! Unselect every point (return the grid to its original state).
    void clearSelection();

    //! Number of selected points.
    std::size_t selectedCount() const;
    //! Grid-space positions of all selected points, row by row.
    std::vector<Vec2> selectedPositions() const;

private:
    std::size_t storageIndex(const GridIndex& index) const;

    int _pointsPerSide;
    //! One flag per point, row-major. unsigned char rather than the std::vector<bool> proxy type.
    std::vector<unsigned char> _selected;
};

#endif // PointGrid_h
