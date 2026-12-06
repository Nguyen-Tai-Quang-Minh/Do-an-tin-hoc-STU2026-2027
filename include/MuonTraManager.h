#ifndef MUON_TRA_H
#define MUON_TRA_H

#include <string>
#include <iostream>

// Thay các header dưới đây bằng tên file header thực tế trong thư mục include/ của bạn
#include "AVLTree.h"
#include "HashTable.h"
#include "DSPhieuMuon.h"
#include "TransactionArray.h"

using namespace std;

class MuonTraManager {
private:
    static const int MAX_BORROW_PER_READER = 5;
    static const long long FINE_PER_DAY = 5000; // 5.000đ / ngày quá hạn

    // Chuyển ngày dạng "YYYY-MM-DD" sang số ngày tương đối để tính chênh lệch
    long long dateToDays( string& dateStr) ;
    bool isValidDateFormat( string& dateStr) ;

public:
    // Đếm số phiếu đang mượn ("BORROWED") của một độc giả
    int countActiveBorrows( DSPhieuMuon& dsPhieu,  string& cmnd) ;

    // Lập phiếu mượn có kiểm tra ràng buộc
    bool lapPhieuMuon(
         string& maPhieu,
         string& cmnd,
         string& isbn,
         string& ngayMuon,
         string& ngayHenTra,
        AVLTree& sachTree,
        HashTable& docGiaTable,
        DSPhieuMuon& dsPhieu,
        TransactionArray& lichSuGD
    );

    // Trả sách, cập nhật trạng thái, hoàn số lượng sách và tính tiền phạt
    bool traSach(
         string& maPhieu,
         string& ngayTra,
        AVLTree& sachTree,
        DSPhieuMuon& dsPhieu,
        TransactionArray& lichSuGD,
        long long& tienPhatOut
    );
};

#endif // MUON_TRA_H