#include "raylib.h"
#include <raymath.h>

#include <cstdint>
#include <cstdlib>
#include <cstring>

constexpr Vector2 ANCHOR_SIZE={10,10};
constexpr Vector2 ANCHOR_HALF={ANCHOR_SIZE.x/2,ANCHOR_SIZE.y/2};

constexpr Vector2 SPLINESAMPLE_SIZE={5,5};
constexpr Vector2 SPLINESAMPLE_HALF={SPLINESAMPLE_SIZE.x/2,SPLINESAMPLE_SIZE.y/2};
constexpr size_t INTERPOLATION_SAMPLES=20;

constexpr bool UNROLL_LERP=1;

struct container {
  void Alloc(size_t elements) {
    void* mem=malloc(elements*sizeof(Vector2));
    if(!data) {
      data=(Vector2*)mem;
      capacity=elements;
      return;
    }

    size_t copy=size;
    if(size > elements) copy=elements;

    memmove(mem,data,sizeof(Vector2)*copy);

    free(data);
    data=(Vector2*)mem;
    size=copy;
    capacity=elements;
  }

  void Push(Vector2 v){
    if(size >= capacity) Alloc(capacity*2);
    data[size++]=v;
  }
  void Pop(){if(!size) return; --size;}

  size_t size=0;
  size_t capacity=0;
  Vector2* data=0;
};

void DrawSpline(Vector2& a1, Vector2& a2, Vector2& a3) {
  for(size_t i=0; i <= INTERPOLATION_SAMPLES; ++i) {
    float t=(float)i/(float)INTERPOLATION_SAMPLES;

    Vector2 point;
    if constexpr(UNROLL_LERP) {
      point.x=(a1.x-2*a2.x+a3.x)*t*t + (2*a2.x-2*a1.x)*t + a1.x;
      point.y=(a1.y-2*a2.y+a3.y)*t*t + (2*a2.y-2*a1.y)*t + a1.y;
    } else {
      Vector2 p1=Vector2Lerp(a1,a2,t);
      Vector2 p2=Vector2Lerp(a2,a3,t);
      point=Vector2Lerp(p1,p2,t);
    }

    DrawRectangleV(point - SPLINESAMPLE_HALF,SPLINESAMPLE_SIZE,RED);
  }
}

void DrawSpline(Vector2& a1, Vector2& a2, Vector2& a3, Vector2& a4) {
  for(size_t i=0; i <= INTERPOLATION_SAMPLES; ++i) {
    float t=(float)i/(float)INTERPOLATION_SAMPLES;

    Vector2 point;
    if constexpr(UNROLL_LERP) {
      point.x=(-a1.x+3*a2.x-3*a3.x+a4.x)*t*t*t + (3*a1.x-6*a2.x+3*a3.x)*t*t + (-3*a1.x+3*a2.x)*t + a1.x;
      point.y=(-a1.y+3*a2.y-3*a3.y+a4.y)*t*t*t + (3*a1.y-6*a2.y+3*a3.y)*t*t + (-3*a1.y+3*a2.y)*t + a1.y;
    } else {
      Vector2 p1=Vector2Lerp(a1,a2,t);
      Vector2 p2=Vector2Lerp(a2,a3,t);
      Vector2 p3=Vector2Lerp(a3,a4,t);
      point=Vector2Lerp(Vector2Lerp(p1,p2,t),Vector2Lerp(p2,p3,t),t);
    }
    
    DrawRectangleV(point - SPLINESAMPLE_HALF,SPLINESAMPLE_SIZE,RED);
  }
}

void DrawCubicSpline(container* container, size_t start) {
  // Check if enough anchors
  if(container->size <= start+3) return;

  auto& a1=container->data[start];
  auto& a2=container->data[start+1];
  auto& a3=container->data[start+2];
  auto& a4=container->data[start+3];

  DrawSpline(a1,a2,a3,a4);
}

void DrawQuadraticSpline(container* container, size_t start) {
  // Check if enough anchors
  if(container->size <= start+2) return;

  auto& a1=container->data[start];
  auto& a2=container->data[start+1];
  auto& a3=container->data[start+2];

  DrawSpline(a1,a2,a3);
}


int main(int argc, char** argv) {
  InitWindow(400,300,"MakeBezier");

  container container;
  container.Alloc(1);

  int mode=KEY_Q;
  bool closing=0;
  
  while(!WindowShouldClose()) {
    BeginDrawing();
    ClearBackground(BLACK);

    if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
      Vector2 mouse=GetMousePosition();
      container.Push(mouse);
    }
    else if(IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) container.Pop();

    if(IsKeyPressed(KEY_Q)) mode=KEY_Q;
    else if(IsKeyPressed(KEY_C)) mode=KEY_C;
    else if(IsKeyPressed(KEY_U)) closing=!closing;

    // Draw spline anchors:
    for(size_t i=0; i < container.size; ++i) {
      Vector2& position=container.data[i];
      DrawRectangleV(position - ANCHOR_HALF,ANCHOR_SIZE,BROWN);
    }

    size_t it=0;
    if(mode == KEY_Q) {
      while(it < container.size){
        DrawQuadraticSpline(&container,it);
        it+=2; // Continue from last iteration's goal anchor
      }
      if(!closing) goto end_splinedraw;

      if(container.size > 3 && !(container.size%2)) {
        Vector2& a1=container.data[container.size-2];
        Vector2& a2=container.data[container.size-1];
        Vector2& a3=container.data[0];
        DrawSpline(a1,a2,a3);
      }
    }
    else {
      while(it < container.size){
        DrawCubicSpline(&container,it);
        it+=3;
      }
      if(!closing) goto end_splinedraw;

      // In order to close the curve, we must have two EXTRA anchors (that where not involved in the while-loop above).
      // Using these two, we can reuse the last anchor and draw a spline to the first anchor in the array.
      // mod 3 exactly because of this reuse.
      if(container.size > 4 && !(container.size%3)) {
        Vector2& a1=container.data[container.size-3];
        Vector2& a2=container.data[container.size-2];
        Vector2& a3=container.data[container.size-1];
        Vector2& a4=container.data[0];
        DrawSpline(a1,a2,a3,a4);
      }
    }  

  end_splinedraw:

    DrawText(TextFormat("Mode=%s",mode==KEY_Q?"QUADRATIC(3)":"CUBIC(4)"),10,10,5,WHITE);
    DrawText(TextFormat("CLOSING=%i",closing),10,20,5,WHITE);
    EndDrawing();
  }

}