// Pixel-independent line icons, drawn in a 24 x 24 coordinate system.
static void glyph(int x,int y,U id,U color){
 H g=0,pen=0;
 if(GdipCreateFromHDC(dc,&g))return;
 GdipSetSmoothingMode(g,4);
 U argb=0xff000000|((color&255)<<16)|(color&0xff00)|(color>>16);
 if(GdipCreatePen1(argb,1.8f*dpi/96,2,&pen)){GdipDeleteGraphics(g);return;}
 GdipSetPenStartCap(pen,2);GdipSetPenEndCap(pen,2);
 #define stroke(a,b,c,d) GdipDrawLineI(g,pen,px(x+(a)),px(y+(b)),px(x+(c)),px(y+(d)))
 #define ring(a,b,c,d) GdipDrawEllipseI(g,pen,px(x+(a)),px(y+(b)),px(c),px(d))
 switch(id){
 case 0xe721:ring(4,4,12,12);stroke(15,15,20,20);break;
 case 0xe711:stroke(6,6,18,18);stroke(6,18,18,6);break;
 case 0xe713:
  stroke(4,6,11,6);ring(11,4,4,4);stroke(15,6,20,6);
  stroke(4,12,7,12);ring(7,10,4,4);stroke(11,12,20,12);
  stroke(4,18,14,18);ring(14,16,4,4);stroke(18,18,20,18);break;
 case 0xe70d:stroke(4,9,12,17);stroke(12,17,20,9);break;
 case 0xe142:
  stroke(4,6,20,6);stroke(4,12,14,12);stroke(4,18,11,18);
  stroke(17,11,17,19);stroke(17,11,22,15);stroke(17,19,22,15);break;
 case 0xe8ee:case 0xe8ed:
  stroke(4,12,4,9);stroke(4,9,7,6);stroke(7,6,19,6);stroke(16,3,19,6);stroke(16,9,19,6);
  stroke(20,12,20,15);stroke(20,15,17,18);stroke(17,18,5,18);stroke(8,15,5,18);stroke(8,21,5,18);
  if(id==0xe8ed){stroke(12,10,12,14);stroke(11,11,12,10);}break;
 case 0xe8b1:
  stroke(3,6,7,6);stroke(7,6,16,18);stroke(16,18,21,18);
  stroke(3,18,7,18);stroke(7,18,10,14);stroke(13,10,16,6);stroke(16,6,21,6);
  stroke(18,3,21,6);stroke(18,9,21,6);stroke(18,15,21,18);stroke(18,21,21,18);break;
 case 0xe74f:case 0xe767:
  stroke(3,9,7,9);stroke(7,9,12,5);stroke(12,5,12,19);stroke(12,19,7,15);stroke(7,15,3,15);stroke(3,15,3,9);
  if(id==0xe74f){stroke(16,10,21,15);stroke(16,15,21,10);}
  else{stroke(16,9,17,12);stroke(16,15,17,12);stroke(19,6,21,10);stroke(21,10,21,14);stroke(21,14,19,18);}break;
 case 0xeb51:case 0xeb52:{
  int points[][2]={{12,20},{4,12},{3,9},{4,6},{6,5},{9,5},{12,8},{15,5},{18,5},{20,6},{21,9},{20,12},{12,20}};
  for(int i=1;i<LEN(points);i++)stroke(points[i-1][0],points[i-1][1],points[i][0],points[i][1]);
  if(id==0xeb52)for(int i=0;i<8;i++)stroke(4+i,9+i,20-i,9+i);
  if(id==0xeb52){stroke(5,7,9,7);stroke(15,7,19,7);}
  break;
 }
 case 0xe995:stroke(5,9,5,15);stroke(10,4,10,20);stroke(15,7,15,17);stroke(20,10,20,14);break;
 }
 #undef ring
 #undef stroke
 GdipDeletePen(pen);GdipDeleteGraphics(g);
}
