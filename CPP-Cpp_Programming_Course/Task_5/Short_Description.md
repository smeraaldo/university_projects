# Introduction
Students should learn:
- levels of exception tolerance;
- schemes for ensuring at least strong exception tolerance;
- memory management using smart pointers;
- a scheme for implementing copy-modification semantics.

# Instruction
You must implement a playlist class template, a container supporting the creation and playback of playlists, available in the cxx namespace with the following declaration:

namespace cxx {
template <typename T, typename P> class playlist;
}

Type T represents the songs to be played. Type P represents the playback parameters for a specific song. Type T has public copy and move constructors, assignment operator(s), and a destructor. Type T has a linear order defined, and all comparisons can be performed on objects of this type. Equality of objects of type T means that they represent the same song. Type P has a public copy constructor and destructor.

Objects of type T can be very large. Care should be taken to use memory sparingly. A playlist can contain multiple iterations of the same song. Only one copy of the same song and one copy of the parameters should be stored for each playlist. The container takes ownership of inserted objects of type T and P, so inserting objects into the playlist must make copies of them. The number of temporary copies made should be minimized.

The container should implement copy-on-write semantics. Copy-on-write is an optimization technique widely used in data structures from the Qt library and, formerly, in std::string implementations. The basic idea is that when a copy of an object is created (in C++ using the copy constructor or the assignment operator), it shares all internal resources (which can be stored in a separate object on the heap) with the source object. This state persists until one of the copies needs to be modified. At that point, the modified object creates its own copy of the resources it is modifying. Providing a non-const reference that allows modification of a structure's state prevents (further) sharing of that structure until the granted reference is invalidated. We assume that such a reference is invalidated upon any modification of the structure.