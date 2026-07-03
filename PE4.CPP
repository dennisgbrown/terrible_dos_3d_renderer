#include <graphics.h>
#include <stdio.h>
#include <stdlib.h>
#include <conio.h>
#include <math.h>
#include <malloc.h>
#include <memory.h>
#include <string.h>
#include <fstream.h>
#include <dos.h>


// keyboard stuff

#define KEYBOARD_INT    0x09         // the keyboard interrupt vector
#define KEY_BUFFER      0x60         // keyboard buffer area
#define KEY_CONTROL     0x61         // keyboard control register
#define INT_CONTROL     0x20         // interrupt control register

// make and break codes for the arrow keys

#define MAKE_RIGHT      77
#define MAKE_LEFT       75
#define MAKE_UP         72
#define MAKE_DOWN       80

#define BREAK_RIGHT     205
#define BREAK_LEFT      203
#define BREAK_UP        200
#define BREAK_DOWN      208

// indices into arrow key state table

#define INDEX_UP        0
#define INDEX_DOWN      1
#define INDEX_RIGHT     2
#define INDEX_LEFT      3






#define VGA_WIDTH  (unsigned int)320
#define VGA_HEIGHT (unsigned int)200

#define SCREEN_WIDTH      320
#define SCREEN_HEIGHT     200

#define LIMIT_WIDTH       319
#define MID_WIDTH         159
#define LIMIT_HEIGHT      199
#define MID_HEIGHT        99

#define VGA_INPUT_STATUS_1    0x3DA
#define VGA_VSYNC_MASK        0x08

#define LEFT  0
#define RIGHT 1

#define MAXFACES   10
#define MAXOBJECTS 10

#define WORLD_X_MAX  10000
#define WORLD_X_MIN -10000
#define WORLD_Z_MAX  10000


#define P_HEIGHT 100


int raw_key = 0;                  // the global raw keyboard data aquired from the ISR

int key_table[4] = {0,0,0,0}; // the key state table for the motion keys

void interrupt (*OldKeyIsr)(...); // holds old keyboard interrupt handler


unsigned char far *videoBuffer = (char far *)0xA0000000L;
unsigned char *doubleBuffer = NULL;

int   order[MAXFACES];
float zAvgs[MAXFACES];

int worldOrder[MAXOBJECTS];
float zCenters[MAXOBJECTS];

int bounds[2][SCREEN_HEIGHT];


float posCosAngle = cos(.05);
float negCosAngle = cos(-.05);
float posSinAngle = sin(.05);
float negSinAngle = sin(-.05);

class polygon
{
//    polygon(int numPoints, int color);

    public:

    int color;
    int numPoints;
    int *x;
    int *y;
    int *z;

    float *ox;
    float *oy;
    float *oz;

    void setNumPoints(int howMany);

};





void polygon::setNumPoints(int howMany)
{
  numPoints = howMany;

  x = new int[numPoints];
  y = new int[numPoints];
  z = new int[numPoints];

  ox = new float[numPoints];
  oy = new float[numPoints];
  oz = new float[numPoints];

}







class polyObject
{
    public:

    int numFaces;
    polygon *faces;

    float xCenter;
    float yCenter;
    float zCenter;

    void init();

    void setNumFaces(int howMany);
    void translate(int dx, int dy, int dz);
    void rotX(float angle);
    void rotY(float angle);
    void rotZ(float angle);

    void rotXPos();
    void rotYPos();
    void rotZPos();

    void rotXNeg();
    void rotYNeg();
    void rotZNeg();

};





void polyObject::setNumFaces(int howMany)
{
  faces = new polygon[howMany];

  numFaces = howMany;
}






void polyObject::init()
{
  for (int i = 0; i < numFaces; i++)
    for (int j = 0; j < faces[i].numPoints; j++)
      {
	faces[i].ox[j] = faces[i].x[j];
	faces[i].oy[j] = faces[i].y[j];
	faces[i].oz[j] = faces[i].z[j];
      }
}





void polyObject::translate(int dx, int dy, int dz)
{
  xCenter += dx;
  yCenter += dy;
  zCenter += dz;

  for (int i = 0; i < numFaces; i++)
    for (int j = 0; j < faces[i].numPoints; j++)
      {
	faces[i].ox[j] += dx;
	faces[i].oy[j] += dy;
	faces[i].oz[j] += dz;
      }
}




void polyObject::rotX(float angle)
{

  float cosAngle = cos(angle);
  float sinAngle = sin(angle);

  float oldY = yCenter;
  float oldZ = zCenter;

  yCenter = (oldY * cosAngle) - (oldZ * sinAngle);
  zCenter = (oldY * sinAngle) + (oldZ * cosAngle);

  for (int i = 0; i < numFaces; i++)
    for (int j = 0; j < faces[i].numPoints; j++)
      {
	oldY = faces[i].oy[j];
	oldZ = faces[i].oz[j];

	faces[i].oy[j] = (oldY * cosAngle) - (oldZ * sinAngle);
	faces[i].oz[j] = (oldY * sinAngle) + (oldZ * cosAngle);
      }
}

void polyObject::rotY(float angle)
{
  float cosAngle = cos(angle);
  float sinAngle = sin(angle);

  float oldX = xCenter;
  float oldZ = zCenter;

  xCenter = (oldX * cosAngle) + (oldZ * sinAngle);
  zCenter = (oldZ * cosAngle) - (oldX * sinAngle);

  for (int i = 0; i < numFaces; i++)
    for (int j = 0; j < faces[i].numPoints; j++)
      {
	oldX = faces[i].ox[j];
	oldZ = faces[i].oz[j];

	faces[i].ox[j] = (oldX * cosAngle) + (oldZ * sinAngle);
	faces[i].oz[j] = (oldZ * cosAngle) - (oldX * sinAngle);
      }
}



void polyObject::rotZ(float angle)
{
  float cosAngle = cos(angle);
  float sinAngle = sin(angle);

  float oldX = xCenter;
  float oldY = yCenter;

  xCenter = (oldX * cosAngle) - (oldY * sinAngle);
  yCenter = (oldX * sinAngle) + (oldY * cosAngle);

  for (int i = 0; i < numFaces; i++)
    for (int j = 0; j < faces[i].numPoints; j++)
      {
	oldX = faces[i].ox[j];
	oldY = faces[i].oy[j];

	faces[i].ox[j] = (oldX * cosAngle) - (oldY * sinAngle);
	faces[i].oy[j] = (oldX * sinAngle) + (oldY * cosAngle);
      }
}




void polyObject::rotXPos()
{
  float oldY = yCenter;
  float oldZ = zCenter;

  yCenter = (oldY * posCosAngle) - (oldZ * posSinAngle);
  zCenter = (oldY * posSinAngle) + (oldZ * posCosAngle);

  for (int i = 0; i < numFaces; i++)
    for (int j = 0; j < faces[i].numPoints; j++)
      {
	oldY = faces[i].oy[j];
	oldZ = faces[i].oz[j];

	faces[i].oy[j] = (oldY * posCosAngle) - (oldZ * posSinAngle);
	faces[i].oz[j] = (oldY * posSinAngle) + (oldZ * posCosAngle);
      }
}

void polyObject::rotYPos()
{
  float oldX = xCenter;
  float oldZ = zCenter;

  xCenter = (oldX * posCosAngle) + (oldZ * posSinAngle);
  zCenter = (oldZ * posCosAngle) - (oldX * posSinAngle);

  for (int i = 0; i < numFaces; i++)
    for (int j = 0; j < faces[i].numPoints; j++)
      {
	oldX = faces[i].ox[j];
	oldZ = faces[i].oz[j];

	faces[i].ox[j] = (oldX * posCosAngle) + (oldZ * posSinAngle);
	faces[i].oz[j] = (oldZ * posCosAngle) - (oldX * posSinAngle);
      }
}



void polyObject::rotZPos()
{
  float oldX = xCenter;
  float oldY = yCenter;

  xCenter = (oldX * posCosAngle) - (oldY * posSinAngle);
  yCenter = (oldX * posSinAngle) + (oldY * posCosAngle);

  for (int i = 0; i < numFaces; i++)
    for (int j = 0; j < faces[i].numPoints; j++)
      {
	oldX = faces[i].ox[j];
	oldY = faces[i].oy[j];

	faces[i].ox[j] = (oldX * posCosAngle) - (oldY * posSinAngle);
	faces[i].oy[j] = (oldX * posSinAngle) + (oldY * posCosAngle);
      }
}


void polyObject::rotXNeg()
{
  float oldY = yCenter;
  float oldZ = zCenter;

  yCenter = (oldY * negCosAngle) - (oldZ * negSinAngle);
  zCenter = (oldY * negSinAngle) + (oldZ * negCosAngle);

  for (int i = 0; i < numFaces; i++)
    for (int j = 0; j < faces[i].numPoints; j++)
      {
	oldY = faces[i].oy[j];
	oldZ = faces[i].oz[j];

	faces[i].oy[j] = (oldY * negCosAngle) - (oldZ * negSinAngle);
	faces[i].oz[j] = (oldY * negSinAngle) + (oldZ * negCosAngle);
      }
}

void polyObject::rotYNeg()
{
  float oldX = xCenter;
  float oldZ = zCenter;

  xCenter = (oldX * negCosAngle) + (oldZ * negSinAngle);
  zCenter = (oldZ * negCosAngle) - (oldX * negSinAngle);

  for (int i = 0; i < numFaces; i++)
    for (int j = 0; j < faces[i].numPoints; j++)
      {
	oldX = faces[i].ox[j];
	oldZ = faces[i].oz[j];

	faces[i].ox[j] = (oldX * negCosAngle) + (oldZ * negSinAngle);
	faces[i].oz[j] = (oldZ * negCosAngle) - (oldX * negSinAngle);
      }
}



void polyObject::rotZNeg()
{
  float oldX = xCenter;
  float oldY = yCenter;

  xCenter = (oldX * negCosAngle) - (oldY * negSinAngle);
  yCenter = (oldX * negSinAngle) + (oldY * negCosAngle);

  for (int i = 0; i < numFaces; i++)
    for (int j = 0; j < faces[i].numPoints; j++)
      {
	oldX = faces[i].ox[j];
	oldY = faces[i].oy[j];

	faces[i].ox[j] = (oldX * negCosAngle) - (oldY * negSinAngle);
	faces[i].oy[j] = (oldX * negSinAngle) + (oldY * negCosAngle);
      }
}





inline void translatePoint(float &X, float &Y, float &Z, int dx, int dy, int dz)
{
  X += dx;
  Y += dy;
  Z += dz;
}




inline void rotXPoint(float &X, float &Y, float &Z, float angle)
{
  float cosAngle = cos(angle);
  float sinAngle = sin(angle);

  float oldY = Y;
  float oldZ = Z;

  Y = (oldY * cosAngle) - (oldZ * sinAngle);
  Z = (oldY * sinAngle) + (oldZ * cosAngle);

}







inline void rotYPoint(float &X, float &Y, float &Z, float angle)
{
  float cosAngle = cos(angle);
  float sinAngle = sin(angle);

  float oldX = X;
  float oldZ = Z;

  X = (oldX * cosAngle) + (oldZ * sinAngle);
  Z = (oldZ * cosAngle) - (oldX * sinAngle);
}






inline void rotZPoint(float &X, float &Y, float &Z, float angle)
{
  float cosAngle = cos(angle);
  float sinAngle = sin(angle);

  float oldX = X;
  float oldY = Y;

  X = (oldX * cosAngle) - (oldY * sinAngle);
  Y = (oldX * sinAngle) + (oldY * cosAngle);
}






void initDoubleBuffer()
{
  doubleBuffer = (char *)farmalloc(VGA_WIDTH * VGA_HEIGHT);
  memset(doubleBuffer, 0, VGA_WIDTH * VGA_HEIGHT);
}





void showDoubleBuffer(char far *buffer)
{
  asm push DS
  asm les DI, videoBuffer
  asm lds SI, buffer
  asm mov CX, 320*200/2
  asm cld
  asm rep movsw
  asm pop DS
}






inline void plotPixelFast(int x, int y, unsigned char color)
{
  doubleBuffer[((y<<8) + (y<<6)) + x] = color;
}




inline void drawHLine(int X1, int X2, int Y, unsigned char color)
{
  memset((doubleBuffer + (Y << 8) + (Y << 6) + X1), color, (X2 - X1 + 1));
}



void updateScreen()
{
  while(!(inp(VGA_INPUT_STATUS_1) & VGA_VSYNC_MASK))
    {
      // retrace is not happening; leave screen alone
    }

  // retrace is happening
  // copy double buffer to video memory

  showDoubleBuffer(doubleBuffer);

  // clear double buffer

  memset(doubleBuffer, 0, VGA_WIDTH * VGA_HEIGHT);

//  memset(doubleBuffer, 76, VGA_WIDTH * (VGA_HEIGHT >> 1));

//  memset(doubleBuffer + (VGA_WIDTH * (VGA_HEIGHT >> 1)) + 1, 96,
//	   VGA_WIDTH * (VGA_HEIGHT >> 1));

  while(inp(VGA_INPUT_STATUS_1) & VGA_VSYNC_MASK)
    {
      // wait for end of retrace
    }
}




inline void boundsSet(int LorR, int Y, int X)
{
  if ((Y > -1) && (Y < SCREEN_HEIGHT))
    {
      if (X < 0)
	{
	  if (LorR == RIGHT)
	    bounds[RIGHT][Y] = WORLD_X_MIN;
	  else
	    bounds[LEFT][Y] = 0;
	}
      else
	{
	  if (X > LIMIT_WIDTH)
	    {
	      if (LorR == LEFT)
		bounds[LEFT][Y] = WORLD_X_MAX;
	      else
		bounds[RIGHT][Y] = LIMIT_WIDTH;
	    }
	  else
	    bounds[LorR][Y] = X;
	}
    }
}





void drawLine(int X1, int Y1, int X2, int Y2)
{
  int mNum;
  int mDen;
  int yStep;

  int newX, newY;

  X1 = X1 + MID_WIDTH;
  X2 = X2 + MID_WIDTH;

  Y1 = MID_HEIGHT - Y1;
  Y2 = MID_HEIGHT - Y2;

  if (Y1 == Y2)
    {
      if (X1 < X2)
	{
	  if (X1 < bounds[LEFT][Y1])
	    boundsSet(LEFT, Y1, X1);
	  if (X2 > bounds[RIGHT][Y1])
	    boundsSet(RIGHT, Y1, X2);
	}
      else
	{
	  if (X2 < bounds[LEFT][Y1])
	    boundsSet(LEFT, Y1, X2);
	  if (X1 > bounds[RIGHT][Y1])
	    boundsSet(RIGHT, Y1, X1);
	}
    }
  else
    {
      if (Y2 < Y1)
	yStep = -1;
      else
	yStep = 1;

      mNum = Y2 - Y1;
      mDen = X2 - X1;

      newX = X1;
      newY = Y1;

      if (newX < bounds[LEFT][newY])
	boundsSet(LEFT, newY, newX);
      if (newX > bounds[RIGHT][newY])
	boundsSet(RIGHT, newY, newX);

      while (!(newY == Y2))
	{
	  newY = newY + yStep;

	  if (mDen != 0)
	    newX = ((float)mDen * ((float)newY - (float)Y1))/(float)mNum + X1;

	  if (newX < bounds[LEFT][newY])
	    boundsSet(LEFT, newY, newX);

	  if (newX > bounds[RIGHT][newY])
	    boundsSet(RIGHT, newY, newX);
	}
    }
}





inline float xProj(float x, float z)
{
//  return (x / exp(.005 * z));

  float returnMe;

//  if (z < -50.0) z = -50.0;

  if (z < 0.0)
    returnMe = x;
  else
    returnMe =  (x / (.88 + .0085 * z));

  return returnMe;

}





inline float yProj(float y, float z)
{
//  return (y / exp(.005 * z));

  float returnMe;

//  if (z < -50.0) z = -50.0;

  if (z < 0.0)
    returnMe = y;
  else
    returnMe =  (y / (.88 + .0085 * z));

  return returnMe;

}





void drawPoly(polygon& drawMe)
{
  int tempX1, tempY1, tempX2, tempY2;

  int i = 0;

  for(i = 0; i < SCREEN_HEIGHT; i++)
    {
      bounds[LEFT][i] = WORLD_X_MAX;
      bounds[RIGHT][i] = WORLD_X_MIN;
    }

  tempX2 = xProj(drawMe.ox[0], drawMe.oz[0]);
  tempY2 = yProj(drawMe.oy[0], drawMe.oz[0]);

  for(i = 1; i < drawMe.numPoints; i++)
    {
      tempX1 = tempX2;
      tempY1 = tempY2;

      tempX2 = xProj(drawMe.ox[i], drawMe.oz[i]);
      tempY2 = yProj(drawMe.oy[i], drawMe.oz[i]);

      drawLine(tempX1, tempY1, tempX2, tempY2);
    }

  tempX1 = tempX2;
  tempY1 = tempY2;

  tempX2 = xProj(drawMe.ox[0], drawMe.oz[0]);
  tempY2 = yProj(drawMe.oy[0], drawMe.oz[0]);

  drawLine(tempX1, tempY1, tempX2, tempY2);

  for(i = 0; i < SCREEN_HEIGHT; i++)
    if ((bounds[LEFT][i] != WORLD_X_MAX) && (bounds[RIGHT][i] != WORLD_X_MIN))
      drawHLine(bounds[LEFT][i], bounds[RIGHT][i], i, drawMe.color);


}




void drawObject(polyObject& drawMe)
{

  int i, j;

  int maxElement;

  int tempElement;
  float tempAvg;

  // compute midpoints of all objects into zAvgs array
  for (i = 0; i < drawMe.numFaces; i++)
    {
      order[i] = i;
      zAvgs[i] = 0.0;

      for (j = 0; j < (drawMe.faces[i]).numPoints; j++)
	zAvgs[i] += (drawMe.faces[i]).oz[j];

      zAvgs[i] /= (drawMe.faces[i]).numPoints;
    }


  // sort polygons by distance from viewer
  for (i = 0; i < (drawMe.numFaces - 1); i++)
    {
      maxElement = i;

      for (j = (i + 1); j < drawMe.numFaces; j++)
	if (zAvgs[j] > zAvgs[maxElement])
	  maxElement = j;

      tempElement = order[i];
      order[i] = order[maxElement];
      order[maxElement] = tempElement;
      tempAvg = zAvgs[i];
      zAvgs[i] = zAvgs[maxElement];
      zAvgs[maxElement] = tempAvg;
    }

  // change: throw out "bad" faces before sort

  // draw polygons in sorted order
  for (i = 0; i < drawMe.numFaces; i++)
    if (zAvgs[i] > 0.0)
      drawPoly(drawMe.faces[order[i]]);

}

#define xLimit 600.0
#define yLimit 600.0
#define zPosLimit 800.0
#define zNegLimit -200.0


inline int inXRange(float xCenter)
{
  return ((xCenter > -xLimit) && (xCenter < xLimit));
}

inline int inYRange(float yCenter)
{
  return ((yCenter > -yLimit) && (yCenter < yLimit));
}

inline int inZRange(float zCenter)
{
  return ((zCenter > zNegLimit) && (zCenter < zPosLimit));
}


void drawWorld(polyObject world[], int numObjects)
{

  int i, j;
  int tempElement, maxElement;
  float tempCenter;

  for (i = 0; i < MAXOBJECTS; i++)
    {
      worldOrder[i] = i;
      zCenters[i] = world[i].zCenter;
    }

  for (i = 0; i < (numObjects - 1); i++)
    {
      maxElement = i;

      for (j = (i + 1); j < numObjects; j++)
	if (zCenters[j] > zCenters[maxElement])
	  maxElement = j;

      tempElement = worldOrder[i];
      worldOrder[i] = worldOrder[maxElement];
      worldOrder[maxElement] = tempElement;
      tempCenter = zCenters[i];
      zCenters[i] = zCenters[maxElement];
      zCenters[maxElement] = tempCenter;
    }

  for (i = 0; i < numObjects; i++)
    if (inXRange(world[worldOrder[i]].xCenter) &&
	inYRange(world[worldOrder[i]].yCenter) &&
	inZRange(world[worldOrder[i]].zCenter))
      drawObject(world[worldOrder[i]]);
}




unsigned char getScanCode(void)
{
  asm mov ah,01h
  asm int 16h
  asm jz empty
  asm mov ah,00h
  asm int 16h
  asm mov al,ah
  asm xor ah,ah
  asm jmp done
  empty:
  asm xor ax,ax
  done:

// since data is in ax it will be returned properly

}


void interrupt far NewKeyInt(...)
{
   asm sti
   asm in al, KEY_BUFFER
   asm xor ah,ah
   asm mov raw_key, ax
   asm in al, KEY_CONTROL
   asm or al, 82h
   asm out KEY_CONTROL,al
   asm and al,7fh
   asm out KEY_CONTROL,al
   asm mov al,20h
   asm out INT_CONTROL,al

   switch(raw_key)
     {
      case MAKE_UP:    // pressing up
	   {
	   key_table[INDEX_UP]    = 1;
	   } break;

      case MAKE_DOWN:  // pressing down
	   {
	   key_table[INDEX_DOWN]  = 1;
	   } break;

      case MAKE_RIGHT: // pressing right
	   {
	   key_table[INDEX_RIGHT] = 1;
	   } break;

      case MAKE_LEFT:  // pressing left
	   {
	   key_table[INDEX_LEFT]  = 1;
	   } break;

      case BREAK_UP:    // releasing up
	   {
	   key_table[INDEX_UP]    = 0;
	   } break;

      case BREAK_DOWN:  // releasing down
	   {
	   key_table[INDEX_DOWN]  = 0;
	   } break;

      case BREAK_RIGHT: // releasing right
	   {
	   key_table[INDEX_RIGHT] = 0;
	   } break;

      case BREAK_LEFT:  // releasing left
	   {
	   key_table[INDEX_LEFT]  = 0;
	   } break;

      default: break;


      } // end switch

}


void updateWorld(polyObject world[], int numObjects)
{
  int i = 0;

  float xSave, ySave, zSave;

  for (i = 0; i < numObjects; i++)
    world[i].translate(0, P_HEIGHT, 0);


//  xSave = world[2].xCenter;
//  ySave = world[2].yCenter;
//  zSave = world[2].zCenter;
//  world[2].translate(-xSave, -ySave, -zSave);
//  world[2].rotY(.5);
//  world[2].translate(xSave, ySave, zSave);

  if (key_table[INDEX_UP])
    for (i = 0; i < numObjects; i++)
	world[i].translate(0, 0, -10);    // UP

  if (key_table[INDEX_DOWN])
    for (i = 0; i < numObjects; i++)
		  world[i].translate(0, 0, 10);     // DOWN

  if (key_table[INDEX_LEFT])
   for (i = 0; i < numObjects; i++)
		  world[i].rotYPos();                  // LEFT

  if (key_table[INDEX_RIGHT])
   for (i = 0; i < numObjects; i++)
		  world[i].rotYNeg();                  // RIGHT

  for (i = 0; i < numObjects; i++)
    world[i].translate(0, -P_HEIGHT, 0);


}




int huge detectVGA()
{
   int driver, mode, sugmode = 0;

   detectgraph(&driver, &mode);
   if ((driver == EGA) || (driver == VGA))
      return sugmode;
   else
      return grError;
}




void checkerrors()
{
   int errorcode;

   errorcode = graphresult();
   if (errorcode != grOk)
   {
      printf("Graphics error: %s\n", grapherrormsg(errorcode));
      printf("Press any key to halt:");
      getch();
      exit(1);
   }
}





void main(int argc, char **argv)
{
  int gdriver, gmode;

  fstream inputWorld(argv[1], ios::in);

  int numObjects;
  inputWorld >> numObjects;

  printf("%d\n", numObjects);


  polyObject *world;


  world = new polyObject[numObjects];

  int numFaces, xCenter, yCenter, zCenter;
  int numPoints, color, x, y, z;

  for (int i = 0; i < numObjects; i++)
  {
    inputWorld >> xCenter;
    inputWorld >> yCenter;
    inputWorld >> zCenter;
    inputWorld >> numFaces;

    printf(" %d %d %d %d", xCenter, yCenter, zCenter, numFaces);

    world[i].setNumFaces(numFaces);
    world[i].xCenter = xCenter;
    world[i].yCenter = yCenter;
    world[i].zCenter = zCenter;

    for (int j = 0; j < numFaces; j++)
    {
      inputWorld >> color;
      inputWorld >> numPoints;

      printf("  %d %d\n", color, numPoints);

      world[i].faces[j].setNumPoints(numPoints);
      world[i].faces[j].color = color;

      for (int k = 0; k < numPoints; k++)
      {
	inputWorld >> x;
	inputWorld >> y;
	inputWorld >> z;


	printf("   %d %d %d\n", x, y, z);

	world[i].faces[j].x[k] = x;
	world[i].faces[j].y[k] = y;
	world[i].faces[j].z[k] = z;
      }
    }

    world[i].init();
  }


//  for (i = 0; i < numObjects; i++)
//    world[i].translate(0, -P_HEIGHT, 0);



///////////////////////////////////////////////////////

  gdriver = installuserdriver("VGA256", detectVGA);
  gdriver = DETECT;
  checkerrors();
  initgraph(&gdriver, &gmode, "");
  checkerrors();

  initDoubleBuffer();







//  char input = getScanCode();

OldKeyIsr = _dos_getvect(KEYBOARD_INT);

_dos_setvect(KEYBOARD_INT, NewKeyInt);

//  while(input != 1)   // ESC
    while(raw_key != 1)
    {
      updateScreen();
      drawWorld(world, numObjects);
      updateWorld(world, numObjects);
//      input = getScanCode();
    }


  _dos_setvect(KEYBOARD_INT, OldKeyIsr);


  closegraph();
  farfree(doubleBuffer);

}
