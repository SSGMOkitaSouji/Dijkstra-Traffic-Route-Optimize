#include "traffic.h"
#include "map_data.h"

bool getMapPreset(int id, MapPreset& preset) {
    switch(id) {
    case 0:
        preset.graph.nodes={{0,90,460,10.7725,106.6980},
            {1,300,280,10.7768,106.6952},{2,330,620,10.7736,106.7034},
            {3,540,250,10.7798,106.6991},{4,580,520,10.7768,106.7032},
            {5,850,220,10.7889,106.7058},{6,860,600,10.7729,106.7060}};
        preset.graph.edges={{0,1,0.8,1},{0,2,2.6,2},{0,6,4.6,2},{1,3,2.2,0},{1,4,0.8,1},
            {2,4,0.5,1},{2,6,1.1,1},{3,4,0.8,0},{3,5,0.4,0},{4,5,1.2,1}};
        preset.names={"Bến Thành","Dinh Độc Lập","Nguyễn Huệ","Đức Bà",
            "Nhà Hát","Thảo Cầm Viên","Bạch Đằng"};
        preset.centerLat=10.7782;
        preset.centerLon=106.7040;
        preset.zoom=15;
        break;
    case 1:
        preset.graph.nodes={{0,90,220,10.8188,106.6520},
            {1,260,330,10.8025,106.6596},{2,500,230,10.7998,106.6780},
            {3,210,580,10.7914,106.6589},{4,470,520,10.7820,106.6818},
            {5,830,270,10.8010,106.7120},{6,820,640,10.7725,106.6980}};
        preset.graph.edges={{0,1,1.8,2},{1,2,2.7,1},{1,3,1.5,0},{3,4,3.2,1},{2,4,2.8,1},
            {2,5,3.0,2},{4,6,2.6,1},{5,6,4.5,0},{1,4,4.0,2}};
        preset.names={"Sân bay Tân Sơn Nhất","Lăng Cha Cả","Phú Nhuận","Bảy Hiền",
            "Dân Chủ","Hàng Xanh","Bến Thành"};
        preset.centerLat=10.7985;
        preset.centerLon=106.6780;
        preset.zoom=13;
        break;
    case 2:
        preset.graph.nodes={{0,880,200,10.8705,106.8030},
            {1,660,240,10.8490,106.7720},{2,870,600,10.7790,106.7930},
            {3,620,500,10.8005,106.7405},{4,330,250,10.8010,106.7120},
            {5,370,640,10.7700,106.7210},{6,100,480,10.7725,106.6980}};
        preset.graph.edges={{0,1,7.0,1},{0,2,16.0,0},{1,3,7.5,1},{1,4,9.0,2},{2,3,6.5,0},
            {3,4,5.0,1},{3,5,4.5,0},{4,6,4.2,2},{5,6,3.0,1}};
        preset.names={"Đại học Quốc gia","Ngã tư Thủ Đức","Cát Lái","An Phú",
            "Hàng Xanh","Thủ Thiêm","Bến Thành"};
        preset.centerLat=10.8130;
        preset.centerLon=106.7540;
        preset.zoom=12;
        break;
    case 3:
        preset.graph.nodes={{0,90,300,10.7402,106.6180},
            {1,300,230,10.7510,106.6500},{2,180,640,10.7205,106.6230},
            {3,500,380,10.7500,106.6870},{4,520,650,10.7200,106.7150},
            {5,720,220,10.7725,106.6980},{6,860,540,10.7290,106.7230}};
        preset.graph.edges={{0,1,4.5,1},{0,2,5.5,0},{1,3,3.0,2},{1,5,5.5,2},{2,4,8.0,0},
            {3,4,4.0,1},{3,5,3.5,2},{4,6,3.5,0},{5,6,7.0,1}};
        preset.names={"Bến xe Miền Tây","Chợ Lớn","Bình Điền","Cầu Chữ Y",
            "Nguyễn Văn Linh","Bến Thành","Phú Mỹ Hưng"};
        preset.centerLat=10.7410;
        preset.centerLon=106.6740;
        preset.zoom=13;
        break;
    default:
        return false;
    }
    for(auto& e:preset.graph.edges)e.traffic=legacyTraffic(e.traffic);
    return true;
}
